# Arjun and Meera

*10 s · 1920×1080 · 24 fps · stereo · all picture and sound generated in C++*

This is the *After School* story (`../after-school`), recast with the characters from two character sheets: Meera and Arjun, both 16 and in class 10.

Meera walks home along a lane under gulmohar trees, holding her books against her chest. Arjun walks a few steps behind. She glances back and catches him looking. He snaps his eyes up to the trees. She turns forward, lowers her eyes and smiles as her cheeks colour, and walks a little faster. Behind her, he looks back at her and smiles.

## From the character sheets

- **Meera:** black hair with a centre parting and two braids over the front of her shoulders, each tied with a white bow. Bindi, gold drop earrings and a nose stud. A navy pleated pinafore over a light-blue check shirt, white socks and black Mary Janes. An olive backpack, and a blue and an orange book held to her chest. Brown eyes and warm skin. Her "Embarrassed" expression: lowered lids, a small smile and a blush.
- **Arjun:** loose black curls falling onto his forehead and round black spectacles. A white short-sleeved shirt with a navy tie and a pocket badge. Navy trousers, a black belt and white trainers. An olive backpack, hands in his pockets and a black watch.

The setting moves from cherry blossom to gulmohar (orange-red flowers with feathery green leaves), with a warm painted wall and pastel houses.

## Build

    bash tools/make.sh preview 90,150 1280   # PNG proofs in build/
    bash tools/make.sh film 1920             # build/arjun-and-meera.mp4 with sound
    ./build/film facetest -0.7               # both heads at one yaw (RGB 640x640 on stdout)

The beats, walk, camera and sound are shared with *After School*. See `src/clock.hpp`. Her skirt is pushed out by whichever leg reaches it, so the stepping knee drapes the cloth instead of passing through it. Falling flowers are kept off the line of sight to both faces.

## Review status

- Done: head rehearsal at front, three-quarter and profile. Skirt and leg checks across a step. Stills checked at the glance and the blush. The encode is 240 frames at 24 fps with AAC stereo.
- Known limits: the hands are simple mitten shapes, and her shirt collar reads as soft lumps. The dark specks are shadows of falling flowers.
- **Not done:** the independent picture and sound review the skill requires, by GPT-6.3-Astra with the Video Tool plugin. That model was not available in this session. Nobody has watched the film in motion or listened to the mix. Treat this cut as unapproved.
