# NYC SKY
We are making Manhattan at night and can be seen from across the East River. The city is built from real New York City data and is lit by procedural windows and wrapped in fog, weather, water reflections and a post-processing chain.

Controls
Move is done by WASD. Space and shift move Up and down Q allows one to mnove 4x faster can look around by draging the mouse all similar to project 5 and 6.

Everything else is in the sidebar on the left. The frame rate is shown above the viewport.

Features:

City:

We used real data for the city, so it's 44,040 actual Manhattan buildings from NYC Open Data, each built from its real shape and height. The windows are all drawn in the shader, so every building looks a little different with its own colors and lit-up rooms. The tall ones also have blinking red lights on top, and there's a starry sky and all the real streets too.

Post-processing:

The scene renders in HDR, so lights can be brighter than white. After that it goes through bloom to make the lights glow, then fog and depth of field, then tonemapping and color grading to give it that nighttime look.

Atmosphere and camera:

The fog is thickest down by the water and thins out as you go up, and faraway buildings fade into the color of the sky. Depth of field blurs whatever's out of focus, and there's a depth view that shows the depth buffer in black and white. For camera paths, you drop points as you fly around and the camera follows a smooth curve through them. 

Terrain, water and weather:

The ground follows the real height of Manhattan, with streets, grass and trees in the parks. The water only shows up where the river actually is, and it moves and reflects the city. There's also rain, snow and fireworks going off from the rooftops, and we use instancing so all of it still runs smoothly.

Code: Everythings measured in meters. The main OpenGL code is in realtime.cpp. Shaders are in resources/shaders/.

Data sources: Building footprints and streets come from NYC Open Data, the water from NYC hydrography data, and the ground height from USGS elevation data.

Known Limitations: N/A

Known Collaborators: Vrishank, Anthony, Lukas


Some features we implemented: 


Image: Videos were too long and wont upload to git but our demo video shows everything. 
<img width="1194" height="879" alt="Screenshot 2026-12-09 at 8 18 56 PM" src="https://github.com/user-attachments/assets/5ac4a97b-0fd4-4632-ad44-8a6a33a7f6d1" />



