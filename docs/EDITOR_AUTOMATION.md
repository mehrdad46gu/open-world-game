Mehdasht Graybox Level Builder

The editor script creates a small test valley using Unreal basic meshes and editor-only Python APIs. It builds the ground, river, footbridge, cabin blockout, trees, rock boundaries, directional sun, Sky Light, Sky Atmosphere, height fog, player start, a physics crate, and an old river marker that can be recorded in the field journal.

The scene's collision is deliberately selective: the ground, bridge, cabin, rocks and tree trunks block movement; the water surface and tree canopies are visual-only so they do not behave like walls. Tree placement avoids the cabin footprint and the bridge rails span the complete test deck.

The directional light is enabled as an atmosphere sun using its documented setter. The Sky Light is made movable and recaptured once after the geometry and atmosphere are present; the script does not attempt to write read-only capture properties.

The scene is a layout and gameplay test, not final art. It still needs real landscape sculpting, foliage assets, water rendering, lighting calibration, sound, and performance measurements.

Run the script inside Unreal Editor only after the QuietAtlas C++ module compiles and the project plugins are enabled. It creates a new map at /Game/Maps/Mehdasht/Mehdasht_Prototype; do not execute it again over an existing edited map. Back up or rename the old map before deliberately rebuilding it.

The script has not yet been executed in an Unreal 5.9 session.
