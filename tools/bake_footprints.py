#!/usr/bin/env python3
"""Download NYC building footprints and bake them into a compact file for the renderer.

Source: NYC Open Data "Building Footprints" (dataset 5zhs-2jue).
Only the standard library is needed:

    python3 tools/bake_footprints.py

Outputs:
    resources/city/manhattan.bin   buildings
    resources/city/manhattan.json  what is in the .bin: counts, units, origin, filters used
    tools/.cache/manhattan.svg     top-down preview for checking the bake by eye (not committed)

This script only fetches, filters and converts units. All geometry (walls, roofs, normals,
UVs) is left to the C++ renderer.

World space written to the file, in meters:
    +x  uptown, along the Manhattan avenues
    +y  up
    +z  crosstown towards the East River, Brooklyn and Queens
The origin is the Empire State Building at sea level.

File layout, little-endian:
    char[4]  "NYCB"
    uint32   version (2)
    uint32   building count
    then per building:
        uint32   BIN, the city's building identification number
        uint8    borough (1 Manhattan, 2 Bronx, 3 Brooklyn, 4 Queens, 5 Staten Island)
        float32  roof height above the ground, meters
        float32  ground elevation above sea level, meters
        uint16   ring count R, at least 1
        then per ring:
            uint16   vertex count N
            N * (float32 x, float32 z)   not closed

The first ring is the building's outline. Any further rings are holes in it, such as
courtyards. Every ring is wound so that for an edge a -> b the wall normal pointing away
from the building is (dz, 0, -dx); holes therefore run the opposite way round to outlines.
Buildings are sorted tallest first.
"""

import argparse
import json
import math
import struct
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

DATASET_URL = "https://data.cityofnewyork.us/resource/5zhs-2jue.json"
PAGE_SIZE = 10000

# Box around Manhattan: (south, west, north, east) in degrees.
BOUNDS = (40.6980, -74.0230, 40.8800, -73.9060)

# Empire State Building.
ORIGIN_LAT = 40.748433
ORIGIN_LON = -73.985656

# The Manhattan street grid is rotated this far clockwise from true north.
GRID_BEARING_DEG = 29.0

EARTH_RADIUS_M = 6371008.8
FEET_TO_METERS = 0.3048

FORMAT_VERSION = 2
MAX_VERTICES = 65535

REPO_ROOT = Path(__file__).resolve().parent.parent
OUTPUT_DIR = REPO_ROOT / "resources" / "city"
CACHE_DIR = Path(__file__).resolve().parent / ".cache"
CACHE_PATH = CACHE_DIR / "footprints_raw.json"


def fetch_page(offset):
    south, west, north, east = BOUNDS
    query = {
        "$select": "bin,base_bbl,height_roof,ground_elevation,feature_code,the_geom",
        "$where": f"within_box(the_geom, {north}, {west}, {south}, {east})",
        "$order": "objectid",
        "$limit": PAGE_SIZE,
        "$offset": offset,
    }
    url = DATASET_URL + "?" + urllib.parse.urlencode(query)
    for attempt in range(4):
        try:
            with urllib.request.urlopen(url, timeout=180) as response:
                return json.load(response)
        except (urllib.error.URLError, TimeoutError) as error:
            if attempt == 3:
                raise
            print(f"  request failed ({error}), retrying", file=sys.stderr)
            time.sleep(5 * (attempt + 1))


def download():
    rows = []
    while True:
        page = fetch_page(len(rows))
        rows.extend(page)
        print(f"  downloaded {len(rows)} rows")
        if len(page) < PAGE_SIZE:
            return rows


def load_rows(refresh):
    if CACHE_PATH.exists() and not refresh:
        print(f"Using cached download {CACHE_PATH} (pass --refresh to download again)")
        return json.loads(CACHE_PATH.read_text())
    print("Downloading from NYC Open Data")
    rows = download()
    CACHE_PATH.parent.mkdir(parents=True, exist_ok=True)
    CACHE_PATH.write_text(json.dumps(rows))
    return rows


def to_world(lon, lat):
    """Longitude and latitude in degrees to (x, z) in meters."""
    east = math.radians(lon - ORIGIN_LON) * math.cos(math.radians(ORIGIN_LAT)) * EARTH_RADIUS_M
    north = math.radians(lat - ORIGIN_LAT) * EARTH_RADIUS_M
    sin_b = math.sin(math.radians(GRID_BEARING_DEG))
    cos_b = math.cos(math.radians(GRID_BEARING_DEG))
    return (east * sin_b + north * cos_b, east * cos_b - north * sin_b)


def signed_area(ring):
    total = 0.0
    for i, (x0, z0) in enumerate(ring):
        x1, z1 = ring[(i + 1) % len(ring)]
        total += x0 * z1 - x1 * z0
    return total / 2


def distance_to_segment(p, a, b):
    dx, dz = b[0] - a[0], b[1] - a[1]
    length_squared = dx * dx + dz * dz
    if length_squared == 0:
        return math.hypot(p[0] - a[0], p[1] - a[1])
    t = ((p[0] - a[0]) * dx + (p[1] - a[1]) * dz) / length_squared
    t = max(0.0, min(1.0, t))
    return math.hypot(p[0] - (a[0] + t * dx), p[1] - (a[1] + t * dz))


def simplify_path(points, tolerance):
    """Douglas-Peucker on an open path; keeps both end points."""
    keep = [False] * len(points)
    keep[0] = keep[-1] = True
    stack = [(0, len(points) - 1)]
    while stack:
        first, last = stack.pop()
        worst, worst_distance = -1, tolerance
        for i in range(first + 1, last):
            d = distance_to_segment(points[i], points[first], points[last])
            if d > worst_distance:
                worst, worst_distance = i, d
        if worst >= 0:
            keep[worst] = True
            stack.append((first, worst))
            stack.append((worst, last))
    return [p for p, kept in zip(points, keep) if kept]


def simplify_ring(ring, tolerance):
    """Drops vertices that move the outline by less than `tolerance` meters."""
    if tolerance <= 0 or len(ring) <= 4:
        return ring
    # Split the ring at two far-apart vertices so each half is an open path.
    far = max(range(len(ring)), key=lambda i: math.dist(ring[i], ring[0]))
    first_half = simplify_path(ring[: far + 1], tolerance)
    second_half = simplify_path(ring[far:] + [ring[0]], tolerance)
    return first_half[:-1] + second_half[:-1]


def clean_ring(coordinates, tolerance, hole=False):
    ring = [to_world(lon, lat) for lon, lat, *_ in coordinates]
    if len(ring) > 1 and ring[0] == ring[-1]:
        ring.pop()

    deduped = []
    for point in ring:
        if not deduped or math.dist(point, deduped[-1]) > 0.01:
            deduped.append(point)
    if len(deduped) > 1 and math.dist(deduped[0], deduped[-1]) <= 0.01:
        deduped.pop()

    ring = simplify_ring(deduped, tolerance)
    if len(ring) < 3:
        return None
    # outlines have positive area, holes negative
    if (signed_area(ring) < 0) != hole:
        ring.reverse()
    return ring


def parse_float(value):
    try:
        return float(value)
    except (TypeError, ValueError):
        return None


def convert(rows, args):
    buildings = []
    skipped = {"other borough": 0, "not a building": 0, "no height": 0,
               "too short": 0, "too small": 0, "bad outline": 0}

    for row in rows:
        bbl = row.get("base_bbl") or ""
        borough = int(bbl[0]) if bbl[:1].isdigit() else 0
        if borough not in args.boroughs:
            skipped["other borough"] += 1
            continue
        # 2100 is a building, 5100 a building under construction, 1006 a cantilevered
        # building. Other codes are garages, sheds, skybridges, tanks and similar.
        if row.get("feature_code") not in ("2100", "5100", "1006"):
            skipped["not a building"] += 1
            continue
        height_feet = parse_float(row.get("height_roof"))
        if height_feet is None or height_feet <= 0:
            skipped["no height"] += 1
            continue
        height = height_feet * FEET_TO_METERS
        if height < args.min_height:
            skipped["too short"] += 1
            continue

        ground = (parse_float(row.get("ground_elevation")) or 0.0) * FEET_TO_METERS
        bin_number = int(parse_float(row.get("bin")) or 0)
        geometry = row.get("the_geom") or {}
        polygons = geometry.get("coordinates") or []
        if geometry.get("type") == "Polygon":
            polygons = [polygons]

        for polygon in polygons:
            if not polygon:
                continue
            # polygon[0] is the outline, the rest are holes such as courtyards
            ring = clean_ring(polygon[0], args.simplify)
            if ring is None or len(ring) > MAX_VERTICES:
                skipped["bad outline"] += 1
                continue
            if signed_area(ring) < args.min_area:
                skipped["too small"] += 1
                continue
            holes = []
            for coordinates in polygon[1:]:
                hole = clean_ring(coordinates, args.simplify, hole=True)
                if hole is not None and -signed_area(hole) >= args.min_hole_area:
                    holes.append(hole)
            if len(holes) + 1 > MAX_VERTICES or any(len(h) > MAX_VERTICES for h in holes):
                skipped["bad outline"] += 1
                continue

            buildings.append({"bin": bin_number, "borough": borough, "height": height,
                              "ground": ground, "ring": ring, "holes": holes})

    buildings.sort(key=lambda b: -b["height"])
    return buildings, skipped


def write_bin(buildings, path):
    with open(path, "wb") as out:
        out.write(b"NYCB")
        out.write(struct.pack("<II", FORMAT_VERSION, len(buildings)))
        for b in buildings:
            rings = [b["ring"]] + b["holes"]
            out.write(struct.pack("<IBffH", b["bin"], b["borough"], b["height"], b["ground"], len(rings)))
            for ring in rings:
                out.write(struct.pack("<H", len(ring)))
                out.write(struct.pack(f"<{2 * len(ring)}f", *[c for point in ring for c in point]))


def extent(buildings):
    xs = [x for b in buildings for x, _ in b["ring"]]
    zs = [z for b in buildings for _, z in b["ring"]]
    return min(xs), max(xs), min(zs), max(zs)


def count_vertices(buildings):
    return sum(len(ring) for b in buildings for ring in [b["ring"]] + b["holes"])


def write_metadata(buildings, skipped, args, path):
    min_x, max_x, min_z, max_z = extent(buildings)
    heights = [b["height"] for b in buildings]
    metadata = {
        "source": DATASET_URL,
        "baked": time.strftime("%Y-%m-%d"),
        "format_version": FORMAT_VERSION,
        "units": "meters",
        "axes": {"+x": "uptown", "+y": "up", "+z": "crosstown towards the East River"},
        "origin": {"what": "Empire State Building", "lat": ORIGIN_LAT, "lon": ORIGIN_LON},
        "grid_bearing_degrees": GRID_BEARING_DEG,
        "filters": {"boroughs": sorted(args.boroughs), "min_height_m": args.min_height,
                    "min_area_m2": args.min_area, "min_hole_area_m2": args.min_hole_area,
                    "simplify_m": args.simplify},
        "buildings": len(buildings),
        "holes": sum(len(b["holes"]) for b in buildings),
        "vertices": count_vertices(buildings),
        "skipped": skipped,
        "height_m": {"min": round(min(heights), 2), "max": round(max(heights), 2)},
        "extent_m": {"x": [round(min_x), round(max_x)], "z": [round(min_z), round(max_z)]},
        "tallest": [{"bin": b["bin"], "height_m": round(b["height"], 1)} for b in buildings[:10]],
    }
    path.write_text(json.dumps(metadata, indent=2) + "\n")


def write_preview(buildings, path):
    """Top-down map: uptown is up, the East River is on the right, brighter is taller."""
    min_x, max_x, min_z, max_z = extent(buildings)
    scale = 0.12  # pixels per meter
    width = (max_z - min_z) * scale
    height = (max_x - min_x) * scale
    tallest = max(b["height"] for b in buildings)

    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:.0f} {height:.0f}" '
             f'width="{width:.0f}" height="{height:.0f}">',
             '<rect width="100%" height="100%" fill="#0b0f1a"/>']
    for b in reversed(buildings):  # tallest drawn last, on top
        t = (b["height"] / tallest) ** 0.5
        color = f"rgb({40 + 215 * t:.0f},{50 + 170 * t:.0f},{90 + 40 * t:.0f})"
        outline = "".join(
            "M" + " ".join(f"{(z - min_z) * scale:.1f},{(max_x - x) * scale:.1f}" for x, z in ring) + "Z"
            for ring in [b["ring"]] + b["holes"])
        parts.append(f'<path d="{outline}" fill="{color}" fill-rule="evenodd"/>')
    parts.append("</svg>")
    path.write_text("\n".join(parts) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--refresh", action="store_true", help="download again instead of using the cache")
    parser.add_argument("--boroughs", default="1", help="comma separated borough numbers to keep (default: 1)")
    parser.add_argument("--min-height", type=float, default=4.0, help="drop buildings shorter than this, meters")
    parser.add_argument("--min-area", type=float, default=20.0, help="drop outlines smaller than this, square meters")
    parser.add_argument("--min-hole-area", type=float, default=10.0,
                        help="drop courtyards and other holes smaller than this, square meters")
    parser.add_argument("--simplify", type=float, default=0.5, help="outline simplification tolerance, meters")
    parser.add_argument("--name", default="manhattan", help="output file name without extension")
    args = parser.parse_args()
    args.boroughs = {int(b) for b in args.boroughs.split(",")}

    rows = load_rows(args.refresh)
    buildings, skipped = convert(rows, args)
    if not buildings:
        sys.exit("No buildings left after filtering.")

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    write_bin(buildings, OUTPUT_DIR / f"{args.name}.bin")
    write_metadata(buildings, skipped, args, OUTPUT_DIR / f"{args.name}.json")
    CACHE_DIR.mkdir(parents=True, exist_ok=True)
    write_preview(buildings, CACHE_DIR / f"{args.name}.svg")

    holes = sum(len(b["holes"]) for b in buildings)
    print(f"{len(rows)} rows downloaded, {len(buildings)} buildings kept with {holes} holes, "
          f"{count_vertices(buildings)} vertices")
    print(f"skipped: {skipped}")
    print(f"tallest: {buildings[0]['height']:.1f} m (BIN {buildings[0]['bin']})")
    print(f"wrote {OUTPUT_DIR / args.name}.bin and .json, preview at {CACHE_DIR / args.name}.svg")


if __name__ == "__main__":
    main()
