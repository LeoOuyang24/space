#ifndef PLAYER_H_INCLUDED
#define PLAYER_H_INCLUDED

#include <tuple>
#include <unordered_set>

#include "objects.h"
#include "colliders.h"
#include "render.h"
#include "item.h"


template<>
struct std::hash<Key::KeyVal>
{
    size_t operator()(const Key::KeyVal& color) const;
};

class Player;

//
struct PlayerCollider : public RectCollider
{
    PlayerCollider(Player& owner, float width, float height);
    bool isOnGround(PhysicsBody& body, Terrain& t);

private:
    Player& owner;
};
struct PlayerRenderer : public TextureRenderer
{
    PlayerRenderer(Player& owner_);
    void render(const Shape& shape, const Color& color);
private:
    Player& owner;
};

//represents an object that may need to be restored if the player dies before landing
//used for things like restoring a gear that was collected followed by the player dying before landing
struct RestoreObject
{
    std::shared_ptr<PhysicsBody> ptr;
    Orient orient;
};

//variables that get reset upon RESET
struct PlayerState
{
    std::vector<RestoreObject> restoreThese;
    std::unordered_set<Key::KeyVal> keys;
    Orient orient; //orientation right before dying
};

struct Player : public Object<PlayerCollider,PlayerRenderer,Player>
{
    static Texture2D PlayerSprite;
    static constexpr int PLAYER_DIMEN = 30;

    static constexpr float PLAYER_MAX_SPEED = 8;
    static constexpr float PLAYER_MAX_AIR_SPEED = 6;//3.5;
    static constexpr float PLAYER_MAX_AIR_FREEFALL_SPEED = PLAYER_MAX_SPEED; //max air speed when freefalling

    static constexpr float PLAYER_GROUND_ACCEL = 0.3; //added to player force every frame
    static constexpr float PLAYER_AIR_ACCEL = 0.2; 

    static constexpr float AIR_FRICTION = 0.98; //number to multiply to speed every frame. Bigger number = less friction. THIS ALSO AFFECTS BOOSTING
    static constexpr float GROUND_FRICTION = 0.85;

    static constexpr Frames PLAYER_AIR_ACCEL_TIME = 3*Globals::FPS; //frames during which player is still allowed to move while in the air, default 3 seconds

    static constexpr float PLAYER_MAX_POWER = 500;

    static constexpr int PLAYER_DIG_RADIUS = 10;

    //set to enable player digging
    //#define ENABLE_MODIFY_TERRAIN
    //set  to enable fuel
    //#define ENABLE_FUEL

    #ifdef ENABLE_FUEL
        static constexpr float MAX_PLAYER_FUEL = 150;
        float fuel = MAX_PLAYER_FUEL;
        void resetFuel(){fuel = MAX_PLAYER_FUEL;}

    #endif

    enum State
    {
        WALKING = 0,
        CHARGING,
        PORTALLING,
        DEAD //currently in dead animation, PhysicsBody::dead is not necessarily true (though it usually would be)
    };

    State state = WALKING;
    PlayerState resetState;

    bool boosted = false;
    std::weak_ptr<PhysicsBody> holding;

    std::unordered_set<Key::KeyVal> keys;
    bool isTangible();

    Player(const Vector2& pos);
    void update(Terrain&);
    void addKey(Key::KeyVal);

    void handleControls(); //all player controls are handled here

    void setState(State newState);

    void saveResetState();
    void addResetObject(PhysicsBody& body);
    void resetPlayer();

    void setHolding(PhysicsBody& obj);
    PhysicsBody* getHolding();

    void setLayer(LayerType layer); //big difference between Player vs PhysicsBody is that we also set the layer of our holding item

    make_getter(aimAngle,float);
    make_getter(dying,int);
    make_getter(power,float);
    
    int getMaterial()
    {
        return material;
    }


private:

    float speed = 0;
    float freeFallTime = -1; //time at which we were off the ground and were no longer affected by gravity
    float aimAngle = 0; //aim for charging
    float power = 0; //charging power
    int dying = 0; //press and hold to die

    double launchTime = 0;

    int material = 0;
    bool faceGravity = false;
};



#endif // PLAYER_H_INCLUDED
