#ifndef ENEMY_H_INCLUDED
#define ENEMY_H_INCLUDED

#include "objects.h"
#include "factory.h"
#include "render.h"
#include "shape.h"
#include "conversions.h"

//accessor that saves startingpos on serializing but sets startingPos and pos upon deserializing. Useful for when save objects that move around without overwriting their original positions
inline auto saveStartPos(PhysicsBody& thing)
{
    return Setter<PhysicsBody,Vector2,[](PhysicsBody& obj, const Vector2& pos){ obj.setPos(pos); return pos; }>(thing,thing.orient.startingPos);
}

struct GrapplePoint : public Object<CircleCollider,TextureRenderer,GrapplePoint>
{
    float ropeLength = 0;
    GrapplePoint();
    void update(Terrain& terrain);
};

template<>
struct Factory<GrapplePoint>
{
    static constexpr std::string ObjectName = "grapple_point";
    using Base = FactoryBase<GrapplePoint,
                                access<GrapplePoint,&GrapplePoint::orient,&Orient::pos>
                                >;
};

struct GrabPoint : public Object<CircleCollider,TextureRenderer,GrabPoint>
{
    GrabPoint()
    {
        collider.radius = 30;
        followGravity = false;
        renderer.setSprite(Globals::Game.Sprites.getSprite("weapon.png"));
    }
    void update(Terrain& terrain);
    void render();
private:
    bool grabbed = false;
};

template<>
struct Factory<GrabPoint>
{
    static constexpr std::string ObjectName = "grab_point";
    using Base = FactoryBase<GrabPoint,
                                saveStartPos
                                >;
};

struct MoveFunc //represents a function that determines how the terrain moves
{
    std::function<Vector2(const Orient& o,const Vector2& starting,float)> moveFunc;
    std::function<std::string()> toString;
    uint16_t duration = 1; //how many frames it takes to complete a full cycle
    uint16_t frame = 0; //used to calculate position, increments each time calcNewPos is called
    Vector2 operator()(const Orient& o,const Vector2& starting)
    {
        frame = (frame+1)%duration;
        if (moveFunc)
        {
            /*Debug::addDeferRender([this,starting,o](){
            
                DrawText3D(GetFontDefault(),
                            std::to_string(frame).c_str(),
                            toVector3(moveFunc(o,starting,static_cast<float>(frame)/duration)),
                        10,10,0,false,WHITE);

            });*/

            return moveFunc(o,starting,static_cast<float>(frame)/duration);
        }
        else
        {
            return starting;
        }
    }
};

struct LaserBeamEnemy : public Object<RectCollider,TextureRenderer,LaserBeamEnemy>
{
    enum RotateFunc : int
    {
        CONSTANT = 0,
        SINE
    };
    float startingRot = 0; //starting rotation in degrees
    float rotSpeed = 0;
    float arc = 0; //arc in degrees
    float beamLength = 100;
    RotateFunc func = SINE;
    MoveFunc movement;

    LaserBeamEnemy()
    {
        followGravity = false;

        collider.width = 100;
        collider.height = 100;
        renderer.sprite = Globals::Game.Sprites.getSprite("laser_beamer.png");
    }

    void render();
    void update(Terrain& t);
    Shape getShape() const; //for collision detection purposes, only the laser beam's shape matters
    void collideWith(PhysicsBody& other);
};

template<>
struct Factory<LaserBeamEnemy>
{
    static constexpr std::string ObjectName = "laser_beamer";
    using Base = FactoryBase<LaserBeamEnemy,
                                //when setting the starting position, also set our actual position to match
                                accessSetter<LaserBeamEnemy,[](LaserBeamEnemy& beamer, const Vector2& pos)
                                {
                                    beamer.setPos(pos);
                                    return pos;
                                }
                                ,&LaserBeamEnemy::orient,&Orient::startingPos>,
                                access<LaserBeamEnemy,&LaserBeamEnemy::arc>,
                                access<LaserBeamEnemy,&LaserBeamEnemy::beamLength>,
                                access<LaserBeamEnemy,&LaserBeamEnemy::startingRot>,
                                access<LaserBeamEnemy,&LaserBeamEnemy::func>,
                                access<LaserBeamEnemy,&LaserBeamEnemy::movement>
                                >;
};

//moving terrain
//the entity itself doesn't matter, rather it exists purely so it works with the rest of the entity frameworks
//construct, Debug mode, etc.
template<typename Collider,ShapeType Shape>
struct MovingTerrain : public Object<Collider,TextureRenderer,MovingTerrain<Collider,Shape>>
{
    MoveFunc calcNewPos;
    Vector2 starting = {3000,3000};
    MovingTerrain() 
    {
        this->followGravity = false;

        this->tint = WHITE;
        this->renderer.setSprite(Globals::Game.Sprites.getSprite("laser_beamer_off.png"));
        //tangible = false;
    }

    virtual void onAdd()
    {
        this->setPos(starting);
    }
    virtual void collideWith(PhysicsBody& other)
    {
        if (other.get_followGravity())
        {
            other.setPos(other.getPos() + moved);
        }
    }

    void update(Terrain& t)
    {
        Vector2 newPos = calcNewPos(this->getOrient(),starting);
        if (newPos != this->getPos())
        {
            moved = newPos - this->getPos();
            this->setPos(newPos);
        }
    }

protected:
    Vector2 moved = {};

};

using CircleTerrain = MovingTerrain<CircleCollider,CIRCLE>;

template<>
struct Factory<CircleTerrain>
{
    static constexpr char ObjectName[] = "circle_terrain";


    using Base = FactoryBase<CircleTerrain,
                    access<CircleTerrain,&CircleTerrain::starting>,
                    access<CircleTerrain,&CircleTerrain::collider,&CircleCollider::radius>,
                    access<CircleTerrain,&CircleTerrain::isPlanet>,
                    access<CircleTerrain,&CircleTerrain::calcNewPos>>;
};

//a circular piece of terrain that disintegrates
struct Disintegrate : public CircleTerrain
{
    Disintegrate() : CircleTerrain()
    {
        
    }
    void render();
    void collideWith(PhysicsBody& other);
    bool isTangible();
private:
    float start = 0;
    static constexpr float TOTAL_DURATION = 10; //seconds until the object reforms
    static constexpr float DISINTEGRATE_TIME = 3; //seconds before object disintegrates

    /**
     * @brief Returns a number from 0-1 representing how disintegrated we are. 1 is perfectly solid. 0 is completely gone. Numbers in between are still solid but in the process of disintegrating.
     * 
     * @return float 
     */
    float getDisintegratedState(); 

    /**
     * @brief We must override serialize since we are inheriting from an Object
     * 
     * @return std::string 
     */
    std::string serialize();
};

template<>
struct Factory<Disintegrate>
{
    static constexpr char ObjectName[] = "disintegrate";

    using Base = FactoryBase<Disintegrate,
                    access<Disintegrate,&Disintegrate::starting>,
                    access<Disintegrate,&Disintegrate::collider,&CircleCollider::radius>,
                    access<Disintegrate,&Disintegrate::isPlanet>,
                    access<Disintegrate,&Disintegrate::calcNewPos>>;
};

struct GravityStream : public Object<RectCollider,ShapeRenderer<RECT>,GravityStream>
{
    Vector2 gravDir = {};
    
    GravityStream()
    {
         followGravity = false;
    }
    GravityStream(const Vector2& gravDir_) :  gravDir(gravDir_)
    {
        followGravity = false;
    }
    //when spawned by editor, stretch as far as possible until we hit terrain
    void onDeserialize();
    void collideWith(PhysicsBody& other);
    void render();
};

template<>
struct Factory<GravityStream>
{
     static constexpr char ObjectName[] = "gravity_stream";

    using Base = FactoryBase<GravityStream,
                    access<GravityStream,&GravityStream::gravDir>,
                    access<GravityStream,&GravityStream::orient,&Orient::pos>,
                    access<GravityStream,&GravityStream::collider,&RectCollider::width>,
                    access<GravityStream,&GravityStream::collider,&RectCollider::height>,
                    access<GravityStream,&GravityStream::orient,&Orient::rotation>>;   
};

struct PushBot : public Object<RectCollider,TextureRenderer,PushBot>
{
    PushBot()
    {
        collider.width = 50;
        collider.height = 50;
        renderer.sprite = Globals::Game.Sprites.getSprite("bot.png");
    }
    virtual void update(Terrain&);
    void onCollide(PhysicsBody& other);
};

template<>
struct Factory<PushBot>
{
    static constexpr std::string ObjectName = "push_bot";
    using Base = FactoryBase<PushBot,
                                access<PushBot,&PushBot::orient,&Orient::pos>,
                                access<PushBot,&PushBot::orient,&Orient::facing>>;
};

struct LargePushBot : public PushBot
{
    LargePushBot()
    {
        collider.width = 200;
        collider.height = 200;
    }
    void activate(int pushAmount = 5); //set push to 5
    virtual void update(Terrain& t);
    void onCollide(PhysicsBody& other);
    std::string serialize();
private:
    int push = 0; // if greater than 0, move to the right and decrement 1
};

template<>
struct Factory<LargePushBot>
{
    static constexpr std::string ObjectName = "large_push_bot";
    using Base = FactoryBase<LargePushBot,
                                access<LargePushBot,&LargePushBot::orient,&Orient::pos>,
                                access<LargePushBot,&LargePushBot::orient,&Orient::facing>>;
};

struct GlowStone : public Object<CircleCollider,TextureRenderer,GlowStone>
{
    GlowStone()
    {
        collider.radius = 200;
        renderer.sprite = Globals::Game.Sprites.getSprite("glowstone.png");
    }
    void onCollide(PhysicsBody& other);
};

template<>
struct Factory<GlowStone>
{
    static constexpr std::string ObjectName = "glow_stone";
    using Base = FactoryBase<GlowStone,
                                access<GlowStone,&GlowStone::orient,&Orient::pos>>;
};

struct CameraMoveRegion : public Object<RectCollider,NoRenderer,CameraMoveRegion>
{
    Vector3 cameraTarget = {};
    CameraMoveRegion()
    {
        collider.width = 100;
        collider.height = 100;
        followGravity = false;
    }
    void collideWith(PhysicsBody& other);
    void update(Terrain& t);
private:
    //keep track of our camera transition animation
    //its important we can cancel it if the player leaves the area before the camera is finished panning
    static std::shared_ptr<Sequencer> transition;

    /**
     * @brief Do a camera transition
     * 
     * @param seq a camera transition to do. Doesn't super matter that it's an r value, but I guess it might be faster?
     */
    void doTransition(Sequencer&& seq);

    bool activated = false;
    bool wasActivated = false;
};

template<>
struct Factory<CameraMoveRegion>
{
    static constexpr char ObjectName[] = "camera_move_region";

    using Base = FactoryBase<CameraMoveRegion,
                    access<CameraMoveRegion,&CameraMoveRegion::orient,&Orient::pos>,
                    access<CameraMoveRegion,&CameraMoveRegion::collider,&RectCollider::width>,
                    access<CameraMoveRegion,&CameraMoveRegion::collider,&RectCollider::height>,
                    access<CameraMoveRegion,&CameraMoveRegion::cameraTarget>>;

};

struct GreatWeapon : public Object<CircleCollider,TextureRenderer,GreatWeapon>
{
    GreatWeapon()
    {
        collider.radius = 700;
        renderer.setSprite(Globals::Game.Sprites.getSprite("weapon.png"));
        isPlanet = BlockType::SOLID;
        followGravity = false;
    }
};

template<>
struct Factory<GreatWeapon>
{
    static constexpr char ObjectName[] = "great_weapon";

    using Base = FactoryBase<GreatWeapon,
                    access<GreatWeapon,&GreatWeapon::orient,&Orient::pos>>;
};

/*struct AIState
{
    std::function<void(PhysicsBody&)> onSetFunc;
    std::function<std::string(PhysicsBody&, double duration)> updateFunc;

    void onSet(PhysicsBody& obj) { if (onSetFunc){onSetFunc(obj); } }
    std::string update(PhysicsBody& obj, double duration) { if (updateFunc) { return updateFunc(obj, duration);} return "";}



};*/

typedef std::function<std::string(PhysicsBody&, double duration)> AIUpdateFunc ;
typedef std::function<AIUpdateFunc(PhysicsBody&)> AIState;

class AIStateTracker
{
    std::string currentStateName = "";
    AIUpdateFunc currentState;
    std::unordered_map<std::string,AIState> states;
    double stateStart = 0;
public:
    void addStates(const std::initializer_list<std::pair<std::string,AIState>>&);
    void setState(std::string newState, PhysicsBody& obj);
    void update(PhysicsBody& obj);
};

struct Hopper : public Object<RectCollider,TextureRenderer,Hopper>
{
    double tired = 0;
    AIStateTracker ai;

    static AIUpdateFunc HopperIdle(PhysicsBody& body);
    static AIUpdateFunc HopperCrawling(PhysicsBody& body);
    static AIUpdateFunc HopperFleeing(PhysicsBody& body);

    Hopper()
    {
        collider.width = 30;
        collider.height = 15;
        renderer.setSprite(Globals::Game.Sprites.getSprite("hopper.png"));
        ai.addStates({
            {"idle",HopperIdle},
            {"crawling",HopperCrawling},
            {"fleeing", HopperFleeing}
        });
        ai.setState("idle",*this);
    }
    void update(Terrain& t);
    //void setState(AIStates newState);

};

template<>
struct Factory<Hopper>
{
    static constexpr char ObjectName[] = "hopper";

    using Base = FactoryBase<Hopper,
                    GetSet<Hopper,&Hopper::getStartingPos,&Hopper::setStartingPos>::create
                    >;
                    //access<Hopper,&Hopper::orient,&Orient::startingPos>>;
};

class Crawler : public Object<RectCollider,TextureRenderer,Crawler>
{
    AIStateTracker ai; 
    static constexpr float FLEE_RADIUS = 50;
    static constexpr float SEARCH_RADIUS = 100;

    static AIUpdateFunc CrawlerIdle(PhysicsBody& body);
    static AIUpdateFunc CrawlerCrawling(PhysicsBody& body);
    static AIUpdateFunc CrawlerFlee(PhysicsBody& body);
public:
    Crawler()
    {
        collider.width = 30;
        collider.height = 30;
        renderer.setSprite(Globals::Game.Sprites.getSprite("crawler.png"));
        ai.addStates({
            {"idle",CrawlerIdle},
            {"crawling",CrawlerCrawling},
            {"fleeing", CrawlerFlee}
        });
    }
    void update(Terrain& t);
};

class Boid : public Object<RectCollider,TextureRenderer,Boid>
{
    AIStateTracker ai; 
public:
    Boid()
    {
        collider.width = 40;
        collider.height = 20;
        renderer.setSprite(Globals::Game.Sprites.getSprite("boid.png"));
        ai.addStates({
            {"gliding",[](PhysicsBody& body)
                    {
                        body.orient.facing = rand()%2;
                        body.orient.rotation += rand()%30*M_PI/180;
                        return [dur=rand()%2+1](PhysicsBody& body, double duration)
                        {
                            return duration >= dur || body.get_onGround() ? "flying" : "gliding";
                        };
                    }},
            {"flying",[](PhysicsBody& body)
                    {
                        return [](PhysicsBody& body, double duration)
                        {
                            Vector2 grav = body.forces.getForce(Forces::GRAVITY);

                            Vector2 facing = body.orient.getFacingVector();
                            Vector2 norm = body.orient.getNormal();
                            if (body.get_onGround())
                            {
                                body.forces.addForce((norm*-10),Forces::JUMP);
                                return "flying";
                            }
                            else if (Vector2LengthSqr(grav) <= 1)
                            {
                                body.forces.addForce(facing*10,Forces::MOVE);
                                return "gliding";
                            }

                            Vector2 projFacing = Vector2DotProduct(grav,facing)/Vector2DotProduct(facing,facing)*facing;
                            Vector2 projNorm = Vector2DotProduct(grav,norm)/Vector2DotProduct(norm,norm)*norm;

                            body.forces.addForce(projFacing + projNorm*-1,Forces::MOVE);
                            return "gliding";
                        };
                    }}
        });
        ai.setState("flying",*this);
    }
    void update(Terrain& t)
    {
        ai.update(*this);
        Object::update(t);
    }
};

class Vine : public Object<CircleCollider,NoRenderer,Vine>
{
    class VineNode : public Object<RectCollider,TextureRenderer,VineNode>
    {
        std::weak_ptr<VineNode> up;
        std::weak_ptr<VineNode> down;

        Vector2 nextDisp = {};
        Vector2 getNextPos();
        std::shared_ptr<PhysicsBody> climber;
    public:
        VineNode()
        {
            //collider.radius = 30;
            collider.width = 30;
            collider.height = 60;
            renderer.setSprite(Globals::Game.Sprites.getSprite("leaf.png"));
            isPlanet = SOLID;
        }
        float getMaxDisp() { return std::max(collider.width,collider.height); }
        void setDown(std::shared_ptr<VineNode> down_) { down = down_; }
        void setUp(std::shared_ptr<VineNode> up_) { up = up_; }
        void interactWith(PhysicsBody& other);
        void collideWith(PhysicsBody& other);
        void update(Terrain& t);
    };
    int length = 20;
public:
    Vine() {}
    void onAdd();
};



#endif // ENEMY_H_INCLUDED
