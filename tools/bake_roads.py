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

from bake_footprints import (BOUNDS, CACHE_DIR, FEET_TO_METERS, GRID_BEARING_DEG, ORIGIN_LAT,
                             ORIGIN_LON, OUTPUT_DIR, PAGE_SIZE, simplify_path, to_world)

DATASET_URL = "https://data.cityofnewyork.us/resource/inkn-q76z.json"
CACHE_PATH = CACHE_DIR / "roads_raw.json"

FORMAT_VERSION = 1
MAX_POINTS = 65535

# The city's roadway types that are paved, at street level and open to cars.
# Left out: 3 bridge, 4 tunnel, 5 boardwalk, 6 path, 7 step street, 8 driveway,
# 11 unknown, 12 non-physical, 14 ferry route.
ROAD_KINDS = {1: "street", 2: "highway", 9: "ramp", 10: "alley", 13: "u-turn"}

# Traffic direction codes: with the line, against the line, two-way.
ONE_WAY_CODES = ("FT", "TF")


def fetch_page(offset):
    south, west, north, east = BOUNDS
    query = {
        "$select": "physicalid,boroughcode,rw_type,status,trafdir,streetwidth,"
                   "number_travel_lanes,number_park_lanes,the_geom",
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


def parse_int(value):
    try:
        return int(float(value))
    except (TypeError, ValueError):
        return None


def clean_path(coordinates, tolerance):
    path = [to_world(lon, lat) for lon, lat, *_ in coordinates]
    deduped = []
    for point in path:
        if not deduped or math.dist(point, deduped[-1]) > 0.01:
            deduped.append(point)
    if len(deduped) < 2:
        return None
    if tolerance > 0 and len(deduped) > 2:
        deduped = simplify_path(deduped, tolerance)
    return deduped


def path_length(path):
    return sum(math.dist(a, b) for a, b in zip(path, path[1:]))


def convert(rows, args):
    roads = []
    skipped = {"other borough": 0, "not a road": 0, "not built": 0, "no width": 0,
               "too narrow": 0, "bad line": 0}

    for row in rows:
        if parse_int(row.get("boroughcode")) not in args.boroughs:
            skipped["other borough"] += 1
            continue
        kind = parse_int(row.get("rw_type"))
        if kind not in ROAD_KINDS:
            skipped["not a road"] += 1
            continue
        # status 2 is a street that has been built; the others are planned or paper streets
        if row.get("status") != "2":
            skipped["not built"] += 1
            continue
        width_feet = parse_int(row.get("streetwidth"))
        if width_feet is None or width_feet <= 0:
            skipped["no width"] += 1
            continue
        width = width_feet * FEET_TO_METERS
        if width < args.min_width:
            skipped["too narrow"] += 1
            continue

        geometry = row.get("the_geom") or {}
        lines = geometry.get("coordinates") or []
        if geometry.get("type") == "LineString":
            lines = [lines]

        for line in lines:
            path = clean_path(line, args.simplify)
            if path is None or len(path) > MAX_POINTS:
                skipped["bad line"] += 1
                continue
            roads.append({
                "id": parse_int(row.get("physicalid")) or 0,
                "kind": kind,
                "travel_lanes": min(parse_int(row.get("number_travel_lanes")) or 0, 255),
                "parking_lanes": min(parse_int(row.get("number_park_lanes")) or 0, 255),
                "one_way": row.get("trafdir") in ONE_WAY_CODES,
                "width": width,
                "path": path,
            })

    roads.sort(key=lambda r: -r["width"])
    return roads, skipped


def write_bin(roads, path):
    with open(path, "wb") as out:
        out.write(b"NYCR")
        out.write(struct.pack("<II", FORMAT_VERSION, len(roads)))
        for r in roads:
            out.write(struct.pack("<IBBBBfH", r["id"], r["kind"], r["travel_lanes"], r["parking_lanes"],
                                  int(r["one_way"]), r["width"], len(r["path"])))
            out.write(struct.pack(f"<{2 * len(r['path'])}f", *[c for point in r["path"] for c in point]))


def extent(roads):
    xs = [x for r in roads for x, _ in r["path"]]
    zs = [z for r in roads for _, z in r["path"]]
    return min(xs), max(xs), min(zs), max(zs)


def count_points(roads):
    return sum(len(r["path"]) for r in roads)


def write_metadata(roads, skipped, args, path):
    min_x, max_x, min_z, max_z = extent(roads)
    widths = [r["width"] for r in roads]
    by_kind = {name: sum(1 for r in roads if r["kind"] == kind) for kind, name in ROAD_KINDS.items()}
    metadata = {
        "source": DATASET_URL,
        "baked": time.strftime("%Y-%m-%d"),
        "format_version": FORMAT_VERSION,
        "units": "meters",
        "axes": {"+x": "uptown", "+y": "up", "+z": "crosstown towards the East River"},
        "origin": {"what": "Empire State Building", "lat": ORIGIN_LAT, "lon": ORIGIN_LON},
        "grid_bearing_degrees": GRID_BEARING_DEG,
        "filters": {"boroughs": sorted(args.boroughs), "kinds": ROAD_KINDS,
                    "min_width_m": args.min_width, "simplify_m": args.simplify},
        "roads": len(roads),
        "points": count_points(roads),
        "length_km": round(sum(path_length(r["path"]) for r in roads) / 1000, 1),
        "by_kind": by_kind,
        "one_way": sum(1 for r in roads if r["one_way"]),
        "without_lane_counts": sum(1 for r in roads if r["travel_lanes"] == 0),
        "skipped": skipped,
        "width_m": {"min": round(min(widths), 2), "max": round(max(widths), 2)},
        "extent_m": {"x": [round(min_x), round(max_x)], "z": [round(min_z), round(max_z)]},
    }
    path.write_text(json.dumps(metadata, indent=2) + "\n")


def write_preview(roads, path):
    """Top-down map: uptown is up, the East River is on the right, lines drawn at road width."""
    min_x, max_x, min_z, max_z = extent(roads)
    scale = 0.12  # pixels per meter
    width = (max_z - min_z) * scale
    height = (max_x - min_x) * scale

    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:.0f} {height:.0f}" '
             f'width="{width:.0f}" height="{height:.0f}">',
             '<rect width="100%" height="100%" fill="#0b0f1a"/>']
    for r in roads:
        color = "#e0b050" if r["kind"] == 2 else "#8090a8" if r["one_way"] else "#c8d0e0"
        points = " ".join(f"{(z - min_z) * scale:.1f},{(max_x - x) * scale:.1f}" for x, z in r["path"])
        parts.append(f'<polyline points="{points}" fill="none" stroke="{color}" '
                     f'stroke-width="{r["width"] * scale:.2f}"/>')
    parts.append("</svg>")
    path.write_text("\n".join(parts) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--refresh", action="store_true", help="download again instead of using the cache")
    parser.add_argument("--boroughs", default="1", help="comma separated borough numbers to keep (default: 1)")
    parser.add_argument("--min-width", type=float, default=3.0, help="drop roads narrower than this, meters")
    parser.add_argument("--simplify", type=float, default=0.3, help="centerline simplification tolerance, meters")
    parser.add_argument("--name", default="roads", help="output file name without extension")
    args = parser.parse_args()
    args.boroughs = {int(b) for b in args.boroughs.split(",")}

    rows = load_rows(args.refresh)
    roads, skipped = convert(rows, args)
    if not roads:
        sys.exit("No roads left after filtering.")

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    write_bin(roads, OUTPUT_DIR / f"{args.name}.bin")
    write_metadata(roads, skipped, args, OUTPUT_DIR / f"{args.name}.json")
    CACHE_DIR.mkdir(parents=True, exist_ok=True)
    write_preview(roads, CACHE_DIR / f"{args.name}.svg")

    print(f"{len(rows)} rows downloaded, {len(roads)} roads kept, {count_points(roads)} points")
    print(f"skipped: {skipped}")
    print(f"wrote {OUTPUT_DIR / args.name}.bin and .json, preview at {CACHE_DIR / args.name}.svg")


if __name__ == "__main__":
    main()
