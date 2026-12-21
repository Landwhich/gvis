#include <iostream>
#include <memory>
#include <stdexcept>

#include "camera.hpp"
#include "context.hpp"
#include "entity.hpp"
#include "mesh.hpp" 
#include "platform.hpp" 
#include "renderer.hpp"
#include "resource_manager.hpp"
#include "texture.hpp"

#include "gv_time.hpp"
// #include "vulkan_shared.h"

// namespace gv = GVIS;

static constexpr uint32_t WIDTH = 800;
static constexpr uint32_t HEIGHT = 600;
static constexpr std::string WINDOW_NAME = "ooOOo gee-vis"; 
constexpr float aspect = static_cast<float>(WIDTH) / static_cast<float>(HEIGHT); 

class GvisApplication {
    Platform* platform = nullptr;
    std::unique_ptr<GraphicsContext> context = nullptr;
    std::unique_ptr<VulkanDevice> device = nullptr;
    std::unique_ptr<Camera> camera = nullptr;
    std::unique_ptr<Renderer> renderer = nullptr;
    std::unique_ptr<ResourceManager> resourceManager = nullptr;
    std::unique_ptr<Registry> registry = nullptr;

    EntityID bullid;
    EntityID roomid;

    public:
    GvisApplication(){

        this->createPlatform();
    
        context = std::make_unique<GraphicsContext>(*platform);
        const DeviceParams config{
            .requiredExts = gv::REQUIRED_DEVICE_EXT,
            .optionalExts = {},
        };
        device = std::make_unique<VulkanDevice>(*context, config); 
        camera = std::make_unique<Camera>(45.0f, aspect, 0.1f, 100.0f);
        renderer = std::make_unique<Renderer>(*device, *context, camera.get());
        setupInput();

        renderer->init();

        resourceManager = std::make_unique<ResourceManager>(*device); 
        registry = std::make_unique<Registry>(); 

        auto width = 8.0f;
        glm::vec3 color{0.75f};
        Mesh::Data floor_data{
            .vertices = {   {{width,0,width}, {color}, {1,1}} , {{-width,0,width}, {color}, {0,1}}, 
                            {{-width,0,-width}, {color}, {0,0}}, {{width,0,-width}, {color}, {1,0}} }
            ,   .indices = { 0, 1, 2, 3, 2, 0 }  
        };
        auto cow_mesh = resourceManager->LoadResource<Mesh>("cow_mesh", Mesh::Loader("cow.obj"));  
        auto floor_mesh = resourceManager->LoadResource<Mesh>("floor", floor_data);  
        auto room_mesh = resourceManager->LoadResource<Mesh>("room_mesh", Mesh::Loader("viking_room.obj"));  
        auto room_tex = resourceManager->LoadResource<Texture>("tex", Texture::Loader("viking_room.png"));  

        auto cow = registry->create("cow");
        cow.attach<Transform>();
        cow.attach<MeshComponent>(cow_mesh.Get());

        auto bull = registry->create("bull");
        bull.attach<Transform>(glm::mat4{});
        bull.get<Transform>()->setPosition({5,0,5});
        bull.attach<MeshComponent>(cow_mesh.Get());
        bullid = bull.ID();

        auto floor = registry->create("floor");
        floor.attach<Transform>();
        floor.get<Transform>()->setPosition({0,-5,0});
        floor.attach<MeshComponent>(floor_mesh.Get());
        floor.attach<TextureComponent>(room_tex.Get());

        auto room = registry->create("viking_room");
        room.attach<Transform>(glm::mat4{});
        room.get<Transform>()->setPosition({-5,-5,15});
        room.get<Transform>()->rotate({glm::radians(-90.f), 0, 0});
        room.get<Transform>()->scale({3,3,3});
        room.attach<MeshComponent>(room_mesh.Get());
        room.attach<TextureComponent>(room_tex.Get());
        roomid = room.ID();

        renderer->createPipeline(PipelineType::DefaultFill);

        //auto pVikingTex = resourceManager->LoadResource<Texture>("viking_tex");  
        // auto pVikingRoom = resourceManager->LoadResource<Mesh>("viking_room", "viking_room.obj");  

        renderer->queueEntity(cow);
        renderer->queueEntity(bull);
        renderer->queueEntity(floor);
        renderer->queueEntity(room);
        renderer->setResources();
    }

    void run(){
        mainLoop();
        cleanup();
    }

    void createPlatform(){
        platform = Platform::getInstance();
        if(platform->init(WIDTH, HEIGHT, WINDOW_NAME) != EXIT_SUCCESS)
            throw std::runtime_error("failed to create glfw window");
    }
        

private:
    void mainLoop(){ 
        std::cout << "STARTING RENDER LOOP\n";
        auto start = gv::Time::Now();
        while (!platform->shouldClose()) {
            platform->poll();

            registry->get<Transform>(bullid)->rotate({0,glm::radians(2.0f),0}); 
            registry->get<Transform>(roomid)->rotate({glm::radians(0.6f), glm::radians(3.6f),0}); 

            registry->updateTransforms();
            
            if (auto buffer = renderer->beginFrame()){
                renderer->beginSwapchainRenderPass(*buffer);


                renderer->endSwapchainRenderPass(*buffer);

                renderer->endFrame();
                device->idle();
            } else std::cerr << "[WARN] cannot start frame\n";

            auto delta = gv::Time::Stop(start);
            renderer->update(delta);

            std::string title {" | Frametime: " + std::to_string(delta) + "ms FPS: " + std::to_string(1000/delta)};
            platform->setWindowTitle(WINDOW_NAME + title);
        }
    }

    void setupInput() {
        platform->setKey(GLFW_KEY_L,            [this]{ platform->close(); });
        platform->setKey(GLFW_KEY_ESCAPE,       [this]{ platform->lockCursor(false); camera->mouseLifted(); });
        platform->setKey(GLFW_MOUSE_BUTTON_1,   [this]{ platform->lockCursor(true); });

        platform->setKey(GLFW_KEY_W,            [this]{ camera->keyboardCallback(Camera::Direction::FORWARD); });
        platform->setKey(GLFW_KEY_S,            [this]{ camera->keyboardCallback(Camera::Direction::BACKWARD); });
        platform->setKey(GLFW_KEY_SPACE,        [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->setKey(GLFW_KEY_E,            [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->setKey(GLFW_KEY_Q,            [this]{ camera->keyboardCallback(Camera::Direction::DOWN); });
        platform->setKey(GLFW_KEY_A,            [this]{ camera->keyboardCallback(Camera::Direction::LEFT); });
        platform->setKey(GLFW_KEY_D,            [this]{ camera->keyboardCallback(Camera::Direction::RIGHT); });

        platform->setScrollCallback([&cam = camera](double x, double y) { cam->zoomCallback( y ); });

        platform->setCursorCallback([&cam = camera](double x, double y) { cam->cursorCallback({ x, y }); });
    }

    void cleanup(){
        platform->cleanup();
        renderer->cleanup();
    }
};

int main(){
    GvisApplication gvis;

    try {
        gvis.run();
    } catch(const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
