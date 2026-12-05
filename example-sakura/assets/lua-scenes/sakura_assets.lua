function makeAssets()
    return {
        textures = {
            Sakura_Checkerboard = { file = "assets/checkerboard.png" },
        },

        props = {
            cube = {
                shader = "checkerboard",
                primitive = "cube",
                set = { DiffuseTexture = "Sakura_Checkerboard" },
            },
            emissiveCube = {
                shader = "standard-pbr",
                primitive = "cube",
                set = { EmissiveColor = {4.0, 4.0, 4.0} },
            },
            moon = {
                shader = "standard-pbr",
                primitive = "cube",
                set = { EmissiveColor = {7.0, 7.0, 9.9} },
            },
            testSphere = {
                shader = "standard-pbr",
                primitive = "sphere",
                set = { BaseColor = {0.8, 0.3, 0.1}, Metallic = 0.8, Roughness = 0.5 },
            },
            anvil = {
                shader = "standard-pbr",
                file = "assets/anvil/scene.gltf",
                set = { [1] = { InputSampler = "point-clamp" } },
            },
            sakura = {
                shader = "standard-pbr",
                file = "assets/sakura/scene.gltf",
                set = { [1] = { InputSampler = "linear-wrap" } },
            },
            sakura2 = {
                shader = "standard-pbr",
                file = "assets/stylized_sakura_tree.glb",
            },
            axe = {
                shader = "standard-phong",
                file = "assets/pixel_molten_axe/scene.gltf",
                lighting = "phong",
                set = { InputSampler = "point-clamp", EmissiveColor = {6.0, 6.0, 6.0} },
            },
            katana = {
                shader = "standard-pbr",
                file = "assets/cyberpunk_katana/scene.gltf",
                set = { EmissiveColor = {6.0, 6.0, 6.0}, Metallic = 0.01 },
            },
            ["rusty-sphere"] = {
                shader = "standard-pbr",
                file = "assets/rusty-sphere/scene.gltf",
            },
            compass = {
                shader = "standard-pbr",
                file = "assets/stylized_magic_compass/scene.gltf",
            },
            book = {
                shader = "standard-pbr",
                file = "assets/book/scene.gltf",
            },
        },
    }
end
