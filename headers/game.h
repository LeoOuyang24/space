#ifndef GAME_H_INCLUDED
#define GAME_H_INCLUDED

#include <memory>
#include <raylib.h>

#include "terrain.h"
#include "sprites.h"
#include "interface.h"
#include "camera.h"

typedef uint16_t Frame;

class Player;


enum struct GameState : uint8_t
{
    MAIN_MENU, //on the main menu
    PLAYING, //playing the game as normal
    WORLD_MAP //on the world map
};

//represents the current state of the game
struct StateLoader
{
    /**
     * @brief Set a new state. If "strict" is true, will only allow certain transitions and will do some additioanl actions. Otherwise just acts as a setter
     * 
     * @param state_ new state
     * @param strict true will only allow certain transitions and will "setup" the next state
     */
    void setState(GameState state_, bool strict = true);
    /**
     * @brief Getter for "state"
     * 
     * @return GameState 
     */
    GameState getState();
    /**
     * @brief Sets up the camera for transitioning to a new world
     * 
     */
    void worldTransition();
private:
    GameState state = GameState::MAIN_MENU;
};

typedef size_t Frames;

struct Globals
{
    static Globals Game;
    static constexpr bool DEBUG = true; //set to true for debug mode
    static constexpr Vector2 DEBUG_SCREEN_DIMEN = Vector2{900,900}; 
    static constexpr int FPS = 60;

    //the bigger the z, the further away from the screen
    static constexpr int MAX_Z = 2500; //furthest away something can be before going out of vision
    static constexpr int SPACE_Z = .01*MAX_Z; //distance between layers if there are 50 layers
    static constexpr int BACKGROUND_Z = MAX_Z - SPACE_Z; //z coordinate of background
    static constexpr int START_Z = BACKGROUND_Z - SPACE_Z*50;
    static constexpr int CAMERA_Z_DISP = 500; //how far the camera is at all times from getCurrentZ(). Constant magic number    static constexpr int CAMERA_Z_DISP = 500; //how far the camera is at all times from getCurrentZ(). Constant magic number

    static Frames getCurrentFrame();

    size_t collects = 0;
    LayerType currentLayer = 0; //layer player is at
    std::shared_ptr<Player> player;

    void init();
    void update();
    void render();

    void setLayer(LayerType layer); //set layer and move the player

    size_t getCollects();
    void addCollects(int val = 1);
    void setCollects(size_t val);

    float getCurrentZ();
    Camera3D getCamera();
    LayerType getCurrentLayer();
    Terrain* getCurrentTerrain();
    void addWorld(std::string_view path); //adds a new world from folder
    void startLoadWorld(const World& world); //load a preexisting world
    void setCurWorldThreaded(CurrentWorld cur);
    CurrentWorld getCurWorld();
    /**
     * @brief Run when a world is loaded
     * 
     */
    void onWorldLoaded(); 
    Texture2D getBG();

    std::shared_ptr<PhysicsBody> addObject(PhysicsBody& body, Orient o);
    std::shared_ptr<PhysicsBody> addObject(PhysicsBody& body, LayerType layer);
    std::shared_ptr<PhysicsBody> addObject(std::shared_ptr<PhysicsBody> ptr, LayerType layer);
    std::shared_ptr<PhysicsBody> addObject(std::shared_ptr<PhysicsBody> ptr);
    PhysicsBody* getPlayer();

    void setState(GameState newState);

    SpritesGlobal Sprites;
    GlobalTerrain terrain;
    ObjectLookup objects;
    Interface interface;
    GameCamera Camera;
    LevelLoader levelLoader;
    StateLoader stateLoader;

    Worlds worlds;
    CurrentWorld curWorld = -1;

private:


    float accum = 0;
    float tick = 1.0/FPS;
    float speed = 1;
    static Frames frame;

    Globals();
};

//global struct that tracks computer information
struct ComputerEnv
{
    static inline Vector2 getScreenDimen()
    {   
         if constexpr (Globals::DEBUG)
        {
            return Globals::DEBUG_SCREEN_DIMEN;
        }
        int current = GetCurrentMonitor();
        return {GetMonitorWidth(current),GetMonitorHeight(current)};
    }
};

#endif // GAME_H_INCLUDED
