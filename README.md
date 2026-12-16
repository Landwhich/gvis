## GVIS engine / sandbox / sim / what have you
<sup><sub>*(GVIS /giːvis/: as in a small german child saying geewiz)*</sup></sub>

Vulkan-based engine project from scratch because I can. Mostly based off khronos tutorials by as I have little to no clue. 

![alt text](image.png)

### Currently supports:
- Mac 14 with MoltenVK
- Windows (soon)

*I'll keep track of a few small ideas / milestones on this project here and the rest on my little project site:* [here](https://quartz.frederich.ca/3D-Graphics-Project)

- [x] **Resources** (small ECS, resource tracker, smart texture and model loading)
- [ ] **A Little Bit of Spice** (Nice camera, AA, better pipelines, )

### Project looks like this guy ⭣
```
.
├── include [using stb and obj rn]
├── resources
│   ├── models
│   └── textures
├── shaders
└── src
    ├── camera
    ├── entity [small ECS]
    │   └── components
    ├── fileio [my own common fileops]
    ├── platform [glfw]
    ├── renderer
    │   └── device [passed around]
    ├── resource [manager and models]
    ├── time
    └── vkutils [slowly removing this]
```

### Building the Project
didn't take long to move to `CMake` and holee it's so much nicer once it's set up
```
cmake -S . -B build
cmake --build build --target run
```

### Dependencies
- `cmake`
- `MoltenVK`
- `stb_image`
- `tinyobj`
- `GLFW`
- `GLM`
