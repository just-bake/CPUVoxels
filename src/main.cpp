#include <SDL3/SDL.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

#include <vector>
#include <iostream>
#include <cstring>
#include <chrono>

const int WORLD_X = 64;
const int WORLD_Y = 64;
const int WORLD_Z = 64;

std::vector<uint8_t> voxels(
    WORLD_X * WORLD_Y * WORLD_Z,
    0
);

auto voxelIndex = [](int x,int y,int z)
{
    return x + WORLD_X * (y + WORLD_Y * z);
};

struct Ray
{
    glm::vec3 origin;
    glm::vec3 direction;
};

struct Camera
{
    glm::vec3 position = {32.0f, 40.0f, -40.0f};

    float yaw = 90.0f;
    float pitch = -20.0f;

    float speed = 20.0f;
    float sensitivity = 0.1f;

    glm::vec3 forward;
    glm::vec3 right;
    glm::vec3 up;

    void updateVectors()
    {
        glm::vec3 direction;

        direction.x = cos(glm::radians(yaw)) *
                      cos(glm::radians(pitch));

        direction.y = sin(glm::radians(pitch));

        direction.z = sin(glm::radians(yaw)) *
                      cos(glm::radians(pitch));

        forward = glm::normalize(direction);

        right = glm::normalize(
            glm::cross(forward, glm::vec3(0,1,0))
        );

        up = glm::normalize(
            glm::cross(right, forward)
        );
    }
};

bool trace(
    Ray ray,
    uint8_t& material,
    glm::vec3& normal)
{
    glm::ivec3 voxel =
        glm::floor(ray.origin);


    glm::ivec3 step(
        ray.direction.x > 0 ? 1 : -1,
        ray.direction.y > 0 ? 1 : -1,
        ray.direction.z > 0 ? 1 : -1
    );


    glm::vec3 tDelta =
    {
        std::abs(1.0f / ray.direction.x),
        std::abs(1.0f / ray.direction.y),
        std::abs(1.0f / ray.direction.z)
    };


    glm::vec3 nextBoundary =
    {
        voxel.x + (step.x > 0),
        voxel.y + (step.y > 0),
        voxel.z + (step.z > 0)
    };


    glm::vec3 tMax =
    {
        (nextBoundary.x-ray.origin.x)
            / ray.direction.x,

        (nextBoundary.y-ray.origin.y)
            / ray.direction.y,

        (nextBoundary.z-ray.origin.z)
            / ray.direction.z
    };


    for(int i=0;i<256;i++)
    {
        if(voxel.x>=0 && voxel.x<WORLD_X &&
           voxel.y>=0 && voxel.y<WORLD_Y &&
           voxel.z>=0 && voxel.z<WORLD_Z)
        {
            uint8_t block =
                voxels[
                    voxelIndex(
                        voxel.x,
                        voxel.y,
                        voxel.z
                    )
                ];

            if(block)
            {
                material = block;
                return true;
            }
        }


        if(tMax.x < tMax.y &&
           tMax.x < tMax.z)
        {
            voxel.x += step.x;
            tMax.x += tDelta.x;
            normal =
                glm::vec3(-step.x,0,0);
        }
        else if(tMax.y < tMax.z)
        {
            voxel.y += step.y;
            tMax.y += tDelta.y;
            normal =
                glm::vec3(0,-step.y,0);
        }
        else
        {
            voxel.z += step.z;
            tMax.z += tDelta.z;
            normal =
                glm::vec3(0,0,-step.z);
        }
    }

    return false;
}

int main(int argc, char* argv[]) {
    // 1. Initialize SDL Video Subsystem
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "Initialization failed: " << SDL_GetError() << "\n";
        return -1;
    }

    const int texWidth = 320;
    const int texHeight = 240;
    const int winWidth = 1920;
    const int winHeight = 1080;

    // 2. Create Window and Renderer (GPU Accelerated)
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("SDL3 Custom Pixels", winWidth, winHeight, 0, &window, &renderer)) {
        std::cerr << "Failed to create window/renderer: " << SDL_GetError() << "\n";
        SDL_Quit();
        return -1;
    }
    SDL_SetWindowRelativeMouseMode(window, true);

    // 3. Create a Streaming Texture
    // Using SDL_PIXELFORMAT_RGBA8888 (4 bytes per pixel)
    SDL_Texture* texture = SDL_CreateTexture(
        renderer, 
        SDL_PIXELFORMAT_RGBA8888, 
        SDL_TEXTUREACCESS_STREAMING, 
        texWidth, texHeight
    );

    if (!texture) {
        std::cerr << "Failed to create texture: " << SDL_GetError() << "\n";
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    std::cout << "Prcessing Voxels" << std::endl;
    for(int z=0; z<WORLD_Z; z++)
    {
        for(int x=0; x<WORLD_X; x++)
        {
            for(int y=0; y<WORLD_Y; y++)
            {
                voxels[voxelIndex(x,y,z)] = y<16 ? 1 : 0;
            }
        }
    }
    voxels[voxelIndex(10, 30, 10)] = 1;
    std::cout << "Finished Voxels" << std::endl;

    // Your local C++ CPU pixel buffer (320x240 pixels * 4 channels)
    std::vector<uint32_t> cpuPixels(texWidth * texHeight, 0x000000FF); // Initialize to Black

    bool running = true;
    SDL_Event event;
    float frameCount = 0;

    auto lastTime = std::chrono::steady_clock::now();

    Camera camera;
    camera.updateVectors();
    
    // Main Loop
    while (running) {

        bool relative = SDL_GetWindowRelativeMouseMode(window);
        // 1. Get current time point
        auto currentTime = std::chrono::steady_clock::now();
        // 2. Calculate elapsed duration between frames
        std::chrono::duration<float> elapsed = currentTime - lastTime;
        // 3. Convert duration to a float value representing seconds
        float deltaTime = elapsed.count();
        // 4. Update lastTime for the next frame iteration
        lastTime = currentTime;

        const bool* keys = SDL_GetKeyboardState(nullptr);
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if(event.type == SDL_EVENT_MOUSE_MOTION && relative){
                camera.yaw += event.motion.xrel *
                            camera.sensitivity * deltaTime;

                camera.pitch -= event.motion.yrel *
                                camera.sensitivity * deltaTime;


                // prevent flipping
                camera.pitch =
                    glm::clamp(camera.pitch, -89.0f, 89.0f);


                camera.updateVectors();
            }
        }

        float velocity =
        camera.speed * deltaTime;

        if(keys[SDL_SCANCODE_ESCAPE]){
            SDL_SetWindowRelativeMouseMode(
                window,
                !relative
            );
        }

        if(relative) {

            if(keys[SDL_SCANCODE_W])
                camera.position += camera.forward * velocity;


            if(keys[SDL_SCANCODE_S])
                camera.position -= camera.forward * velocity;


            if(keys[SDL_SCANCODE_A])
                camera.position -= camera.right * velocity;


            if(keys[SDL_SCANCODE_D])
                camera.position += camera.right * velocity;


            // vertical movement
            if(keys[SDL_SCANCODE_SPACE])
                camera.position.y += velocity;


            if(keys[SDL_SCANCODE_LCTRL])
                camera.position.y -= velocity;

        }

        for(int y = 0; y < texHeight; y++)
        {
            for(int x = 0; x < texWidth; x++)
            {
                // Normalized screen coordinates
                float u =
                    (x / (float)texWidth - 0.5f);

                // Flip vertical screen direction
                float v =
                    (0.5f - y / (float)texHeight);


                float aspect =
                    texWidth / (float)texHeight;


                glm::vec3 direction =
                    glm::normalize(
                        camera.forward +
                        camera.right * (u * aspect) +
                        camera.up * v
                    );


                Ray ray
                {
                    camera.position,
                    direction
                };


                uint8_t material;
                glm::vec3 normal;


                uint32_t color;


                if(trace(ray, material, normal))
                {
                    glm::vec3 light =
                        glm::normalize(
                            glm::vec3(-1, 1, -1)
                        );


                    float brightness =
                        glm::max(
                            glm::dot(normal, light),
                            0.0f
                        );


                    uint8_t c =
                        static_cast<uint8_t>(
                            brightness * 255
                        );


                    color =
                        (c << 24) |
                        (c << 16) |
                        (c << 8) |
                        255;
                }
                else
                {
                    // Sky gradient placeholder
                    color =
                        (120 << 24) |
                        (180 << 16) |
                        (255 << 8) |
                        255;
                }


                cpuPixels[y * texWidth + x] = color;
            }
        }
        // 5. Upload Pixels to GPU Texture via Locking
        void* texturePixels = nullptr;
        int pitch = 0; // Length of a row in bytes
        
        if (SDL_LockTexture(texture, nullptr, &texturePixels, &pitch)) {
            // Copy line by line to safely match the GPU pitch padding requirements
            for (int y = 0; y < texHeight; ++y) {
                uint32_t* dstRow = (uint32_t*)((uint8_t*)texturePixels + (y * pitch));
                uint32_t* srcRow = &cpuPixels[y * texWidth];
                std::memcpy(dstRow, srcRow, texWidth * sizeof(uint32_t));
            }
            SDL_UnlockTexture(texture);
        }

        // 6. Render Frame
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr); // Automatically handles scaling
        SDL_RenderPresent(renderer);
    }

    // 7. Cleanup
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
