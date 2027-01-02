# V6
- Enforced all 7 physical-realism and zero-quantum-tunneling rules across all 63 shots (verified start, middle, and end):
- Added explicit seat_z support to actor() so every seated character sits flush on top of chairs (0.48m), sofas (0.56m), and train benches (0.55m) with zero sinking or floating; offset blink phase so Frame 0 starts with open eyes.
- Fixed all desk/counter torso clearances (+1.5cm to +6.5cm) in Office Finance, Research Lab 1, Research Lab 2, Warehouse Stock, and Pack Detail; laptops face seated users (+Y) directly under hands with real keyboard contact.
- Attached held props directly to IK-solved world hand coordinates (pack_detail moving shoe/jacket, doorstep parcel carry + deep-crouch placement onto mat, train caller phone at ear, showroom B brochure/swatch) for 0.000m detachment.
- Full natural doorstep sequence: walk forward up clear walkway -> stop -> deep crouch placing parcel flush on mat -> release & stand smoothly -> turn 180 degrees -> walk strictly forward down walkway (zero moonwalking, zero snapping).
