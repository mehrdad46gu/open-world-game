# Mehdasht Graybox Level Builder

The editor script creates a small test valley using Unreal basic meshes and editor-only Python APIs. It builds the ground, river, footbridge, cabin blockout, trees, rock boundaries, directional sun, Sky Light, Sky Atmosphere, height fog, player start, a physics crate, and an old river marker that can be recorded in the field journal.

The directional light is enabled as an atmosphere sun using its documented setter. The Sky Light is made movable and recaptured once after the geometry and atmosphere are present; the script does not attempt to write read-only capture properties.

The scene is a layout and gameplay test, not final art. It still needs real landscape sculpting, Nanite-ready environment meshes where appropriate, foliage assets, water material, lighting calibration, sound, and performance measurements.

Run the script inside Unreal Editor only after the QuietAtlas C++ module compiles and the project plugins are enabled. The script has not yet been executed in an Unreal 5.9 session.
