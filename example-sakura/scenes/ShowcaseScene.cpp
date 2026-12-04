#include "ShowcaseScene.h"

#include <include-glfw.h>

#include "BeRenderPass.h"
#include "camera-tools/BeOrbitCameraController.h"
#include "camera-tools/BeFreeCameraController.h"
#include "BeCamera.h"
#include "BeInput.h"
#include "BeMaterial.h"
#include "BeMeshPrimitives.h"
#include "BeProp.h"
#include "BeRenderer.h"
#include "BeTexture.h"
#include "BeWindow.h"
#include "standard-game/Components.h"
#include "standard-game/BeStandardGame.h"
#include "scenes/BeSceneManager.h"
#include "BeAssetRegistry.h"
#include "BeShaderLibrary.h"
#include "BeShader.h"
#include "standard-render-machine/BeStandardRenderMachine.h"

// brace(0.85) -ease-in-> peak(1.2) at t=0.5 -ease-out-> settle(1.0) at t=1.0
// scale crosses 1.0 on the way up at ~t=0.33, which is when the swap fires
static auto ExpandCurve(float t) -> float {
    constexpr float peak = 1.1f;
    t = glm::clamp(t, 0.f, 1.f);
    if (t < 0.5f) {
        float s = t / 0.5f;
        return glm::mix(0.85f, peak, s * s * s);
    } else {
        float s = (t - 0.5f) / 0.5f;
        return glm::mix(peak, 1.0f, 1.f - (1.f - s) * (1.f - s) * (1.f - s));
    }
}

ShowcaseScene::ShowcaseScene(BeStandardGame* game) : BeStandardFullScene(game) {}
ShowcaseScene::~ShowcaseScene() = default;

void ShowcaseScene::Prepare() {
    BeStandardFullScene::Prepare();

    _orbitCameraController = std::make_unique<BeOrbitCameraController>(_camera.get());
    _freeCameraController = std::make_unique<BeFreeCameraController>(_camera.get());
}

auto ShowcaseScene::DefineSettings() -> void {
    _camera->NearPlane = 0.1f;
    _camera->FarPlane = 200.0f;
    _machine->UniformMaterial->SetFloat3("AmbientColor", glm::vec3(0.0f));
}

auto ShowcaseScene::DefineAssets() -> void {
    LoadModels(*_machine);

    _machine->DeclareGBufferTarget("Showcase_BaseColor",         SenFormat::R11G11B10_Float);
    _machine->DeclareGBufferTarget("Showcase_WorldNormal",       SenFormat::RGBA16_Float);
    _machine->DeclareGBufferTarget("Showcase_SpecularShininess", SenFormat::RGBA8_Unorm);
    _machine->DeclareGBufferTarget("Showcase_Emissive",          SenFormat::R11G11B10_Float);
    _machine->DeclareDepthTarget        ("Showcase_Depth",             SenFormat::Depth32);
    _machine->DeclareTextureTarget      ("Showcase_FXAAOutput",        SenFormat::R11G11B10_Float);
    _machine->DeclareTextureTarget      ("Showcase_PixelOutput",       SenFormat::R11G11B10_Float);
}

auto ShowcaseScene::LoadModels(BeStandardRenderMachine& machine) -> void {
    auto standardShader = BeShaderLibrary::GetShader("standard-pbr");

    _assetRegistry.AddProp("ramen",           machine.LoadProp("assets/ramen/scene.gltf",            standardShader));
    _assetRegistry.AddProp("still-life",      machine.LoadProp("assets/still-life/scene.gltf",       standardShader));
    _assetRegistry.AddProp("fiesta-tea",      machine.LoadProp("assets/fiesta_tea/scene.gltf",       standardShader));
    _assetRegistry.AddProp("honeydew_melons", machine.LoadProp("assets/honeydew_melons/scene.gltf",  standardShader));
    _assetRegistry.AddProp("hunger_games",    machine.LoadProp("assets/hunger_games/scene.gltf",     standardShader));
    _assetRegistry.AddProp("pickles",         machine.LoadProp("assets/pickles/scene.gltf",          standardShader));
    _assetRegistry.AddProp("watermelons",     machine.LoadProp("assets/watermelons/scene.gltf",      standardShader));
    _assetRegistry.AddProp("apfel",           machine.LoadProp("assets/apfel/scene.gltf",            standardShader));
    _assetRegistry.AddProp("eggplant",        machine.LoadProp("assets/eggplant/scene.gltf",         standardShader));
    _assetRegistry.AddProp("tomatoes",        machine.LoadProp("assets/tomatoes/scene.gltf",         standardShader));
    
    const auto flowerPot = machine.LoadProp("assets/pixel-flower-pot/scene.gltf", standardShader);
    _assetRegistry.AddProp("flower-pot", flowerPot);
    for (const auto& surface : flowerPot->Surfaces) {
        surface.Material->SetSampler("InputSampler", BeShaderLibrary::GetSampler("point-clamp"));
    }

    const auto headset = machine.LoadProp("assets/headset/scene.gltf", standardShader);
    _assetRegistry.AddProp("headset", headset);
    for (const auto& surface : headset->Surfaces) {
        surface.Material->SetSampler("InputSampler", BeShaderLibrary::GetSampler("point-clamp"));
    }

    const auto skycube = machine.CreateProp(BeMeshPrimitives::Cube(), standardShader, "geometry-main");
    skycube->Surfaces[0].Material->SetFloat3("BaseColor", HexColor("#FAC8CD"));
    machine.SetDrawState(skycube->Surfaces[0],BeDrawState::Create(*standardShader).SetCull(SenCull::Front).Build());
    _assetRegistry.AddProp("skycube", skycube);
}

auto ShowcaseScene::CreateObjects() -> void {
    _showcasedEntity = CreateEntity(_registry
        ,NameComponent { .Name = "showcased-object" }
        ,TransformComponent { }
        ,RenderComponent { .Prop = _assetRegistry.GetProp("ramen").lock(), .CastShadows = true }
    );
    CreateEntity(_registry
        ,NameComponent { .Name = "skycube" }
        ,TransformComponent { .Position = glm::vec3(0), .Rotation = glm::quat(), .Scale = glm::vec3(100) }
        ,RenderComponent { .Prop = _assetRegistry.GetProp("skycube").lock(), .CastShadows = true }
    );
    CreateEntity(_registry
        ,NameComponent { .Name = "Moon" }
        ,SunLightComponent {
            .Direction = { -1, -1, -1 },
            .Color = glm::vec3(0.7f, 0.7f, 0.99),
            .Power = (1.0f / 0.7f) * 0.7f,
            .CastsShadows = true,
            .ShadowCameraDistance = 100.0f,
            .ShadowMapWorldSize = 60.0f,
            .ShadowNearPlane = 0.1f,
            .ShadowFarPlane = 400.0f,
        }
    );
}

auto ShowcaseScene::DefineScene() -> void {
    _registry.clear();
    CreateObjects();
}

auto ShowcaseScene::DefinePasses() -> void {
    _machine->ClearPasses();
    _machine->AddGeometryPass();

    const auto& fxaaScheme = BeShaderLibrary::GetShaderScheme(*BeShaderLibrary::GetShader("fxaa"), "main");
    const auto fxaaMaterial = BeMaterial::Create(fxaaScheme);
    fxaaMaterial->SetTexture("ColorTexture", _machine->GetRenderTexture("Showcase_BaseColor"));
    _machine->AddFullscreenPass(BeShaderLibrary::GetShader("fxaa"), fxaaMaterial, { "Showcase_FXAAOutput" });

    const char* backbufferInput = "Showcase_FXAAOutput";
    if (_pixelationEnabled) {
        const auto& pixelScheme = BeShaderLibrary::GetShaderScheme(*BeShaderLibrary::GetShader("pixelation"), "main");
        const auto pixelMaterial = BeMaterial::Create(pixelScheme);
        pixelMaterial->SetTexture("ColorTexture", _machine->GetRenderTexture("Showcase_FXAAOutput"));
        pixelMaterial->SetTexture("DepthTexture", _machine->GetRenderTexture("Showcase_Depth"));
        pixelMaterial->SetFloat1("PixelSize", _pixelSize);
        pixelMaterial->SetFloat1("EdgeEnabled", _pixelEdgesEnabled ? 1.0f : 0.0f);
        _machine->AddFullscreenPass(BeShaderLibrary::GetShader("pixelation"), pixelMaterial, { "Showcase_PixelOutput" });
        backbufferInput = "Showcase_PixelOutput";
    }

    _machine->AddBackbufferPass(backbufferInput);
    _machine->InitialisePasses();
}

void ShowcaseScene::Tick(float deltaTime) {
    if (_game->Input->GetKeyDown(GLFW_KEY_ESCAPE)) {
        _game->Input->SetMouseCapture(false);
        _game->SceneManager->RequestSceneChange("menu");
        return;
    }

    auto startBrace = [&](int key, const char* model, const char* color, TransformComponent t) {
        if (!_animatedTransitions) {
            ChangeShowcase(model, color, t);
            return;
        }
        _pendingModel = model;
        _pendingColor = color;
        _pendingTransform = t;
        _heldKey = key;
        _popState = PopState::Bracing;
        _braceTime = 0.f;
    };

    if (_game->Input->GetKeyDown(GLFW_KEY_1)) {
        startBrace(GLFW_KEY_1, "ramen",          "#FAC8CD", TransformComponent());
    } else if (_game->Input->GetKeyDown(GLFW_KEY_2)) {
        startBrace(GLFW_KEY_2, "still-life",     "#D0D0C4", TransformComponent { .Position = { 0.f, 1.f, 0.f }, .Scale = glm::vec3(4.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_3)) {
        startBrace(GLFW_KEY_3, "headset",        "#84DCC6", TransformComponent { .Position = { 0, -0.5, 0 }, .Scale = glm::vec3(2.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_4)) {
        startBrace(GLFW_KEY_4, "honeydew_melons","#855C36", TransformComponent { .Position = { 0.f, 1.f, 0.f } });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_5)) {
        startBrace(GLFW_KEY_5, "hunger_games",   "#39708E", TransformComponent { .Position = { 0.f, 3.f, 0.f }, .Scale = glm::vec3(2.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_6)) {
        startBrace(GLFW_KEY_6, "flower-pot",     "#E5D372", TransformComponent { .Position = { 0.f, -2.f, 0.f }, .Scale = glm::vec3(2.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_7)) {
        startBrace(GLFW_KEY_7, "watermelons",    "#A3A17B", TransformComponent { .Position = { 0.f, 1.f, 0.f }, .Scale = glm::vec3(90.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_8)) {
        startBrace(GLFW_KEY_8, "apfel",          "#73615E", TransformComponent { .Position = { 0.f, 1.f, 0.f }, .Scale = glm::vec3(2.f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_9)) {
        startBrace(GLFW_KEY_9, "eggplant",       "#E1D5F2", TransformComponent { .Position = { 0.f, 1.f, 0.f }, .Scale = glm::vec3(0.2f) });
    } else if (_game->Input->GetKeyDown(GLFW_KEY_0)) {
        startBrace(GLFW_KEY_0, "tomatoes",       "#E4FDE1", TransformComponent { .Position = { 0.f, 1.f, 0.f }, .Scale = glm::vec3(2.f) });
    }

    if (_heldKey != -1 && _game->Input->GetKeyUp(_heldKey)) {
        if (_popState == PopState::Bracing) {
            _popState = PopState::Expanding;
            _expandTime = 0.f;
            _swapDone = false;
        }
        _heldKey = -1;
    }

    if (_popState == PopState::Bracing) {
        _braceTime = glm::min(_braceTime + deltaTime, _braceDuration);
    }

    if (_popState == PopState::Expanding) {
        _expandTime += deltaTime;
        if (_expandTime >= _expandDuration) {
            _popState = PopState::Idle;
        }
    }

    if (_game->Input->GetKeyDown(GLFW_KEY_C)) {
        _useOrbitCamera = !_useOrbitCamera;
    }

    if (_game->Input->GetKeyDown(GLFW_KEY_T)) {
        _animatedTransitions = !_animatedTransitions;
        _popState = PopState::Idle;
        _heldKey = -1;
    }

    if (_game->Input->GetKeyDown(GLFW_KEY_P)) {
        _pixelationEnabled = !_pixelationEnabled;
        DefinePasses();
    }

    if (_game->Input->GetKeyDown(GLFW_KEY_O) && _pixelationEnabled) {
        _pixelEdgesEnabled = !_pixelEdgesEnabled;
        DefinePasses();
    }

    if (_pixelationEnabled) {
        if (_game->Input->GetKeyDown(GLFW_KEY_MINUS)) {
            _pixelSize = std::max(1.0f, _pixelSize - 2.0f);
            DefinePasses();
        }
        if (_game->Input->GetKeyDown(GLFW_KEY_EQUAL)) {
            _pixelSize = std::min(64.0f, _pixelSize + 2.0f);
            DefinePasses();
        }
    }

    if (_useOrbitCamera) {
        _game->Input->SetMouseCapture(false);
        _orbitCameraController->Update(deltaTime, _game->Input.get());
    } else {
        _freeCameraController->Update(deltaTime, _game->Input.get());
    }

    {
        float scaleMult = 1.f;
        if (_animatedTransitions) {
            if (_popState == PopState::Bracing) {
                float t = _braceTime / _braceDuration;
                float eased = 1.f - (1.f - t) * (1.f - t);
                scaleMult = glm::mix(1.0f, _braceScale, eased);
            } else if (_popState == PopState::Expanding) {
                scaleMult = ExpandCurve(_expandTime / _expandDuration);
                if (!_swapDone && scaleMult >= 1.f) {
                    ChangeShowcase(_pendingModel, _pendingColor, _pendingTransform);
                    _swapDone = true;
                }
            }
        }
        auto& transform = _registry.get<TransformComponent>(_showcasedEntity);
        transform = _showcasedTransform;
        transform.Scale *= scaleMult;
    }

    BeStandardFullScene::Tick(deltaTime);
}

auto ShowcaseScene::ChangeShowcase(
    const std::string& modelName,
    const std::string& hxcolor,
    const TransformComponent& adjustedTransform
) -> void {
    _showcasedTransform = adjustedTransform;
    _registry.get<RenderComponent>(_showcasedEntity).Prop = _assetRegistry.GetProp(modelName).lock();

    auto view = _registry.view<NameComponent, RenderComponent>();
    for (auto [entity, name, render] : view.each()) {
        if (name.Name == "skycube") {
            render.Prop->Surfaces[0].Material->SetFloat3("BaseColor", HexColor(hxcolor.c_str()));
        }
    }
}
