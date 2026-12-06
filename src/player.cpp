#include <iostream>
#include <algorithm>

#include "../headers/resources_math.h"

#include "../headers/player.h"

#include "../headers/debug.h"
#include "../headers/game.h"

#include "../headers/item.h"
#include "../headers/sequencer.h"
#include "../headers/raylib_helper.h"

size_t std::hash<Key::KeyVal>::operator()(const Key::KeyVal& val) const
{
    //basically colors are hashed based on their hex value
    return (val.r  << 24) + (val.g << 16) + (val.b << 8) + val.a;
}

Texture2D Player::PlayerSprite;

PlayerCollider::PlayerCollider(Player& owner_, float width, float height) : RectCollider{width,height}, owner(owner_)
{

}

bool PlayerCollider::isOnGround(PhysicsBody& body, Terrain& t)
{
    if (!owner.isTangible())
    {
        return false;
    }
    if (Globals::Game.terrain.get_gravityMode() == GlobalTerrain::PLANET)
    {
        Shape upperThreeQuarter = body.getShape();
        if (!owner.get_onGround())
        {
            upperThreeQuarter.orient.pos += body.orient.getNormal()*(upperThreeQuarter.collider.dimens.y/2*-0.25);
            upperThreeQuarter.collider.dimens.y *= 0.75;
        }
        return t.isBlockType(upperThreeQuarter,SOLID); //player can only be on ground if on solid ground
    }
    return RectCollider::isOnGround(body,t);

}

PlayerRenderer::PlayerRenderer(Player& owner_) : owner(owner_)
{

}

void PlayerRenderer::render(const Shape& shape,const Color& color)
{

    Vector2 mousePos = screenToWorld(GetMousePosition(),Globals::Game.getCamera(),Globals::Game.getCurrentZ());

    Shape shape2 = shape;
    switch (owner.state)
    {
    case Player::State::CHARGING:
        {
            shape2.orient.rotation += owner.get_aimAngle();
            DrawLine3D({shape2.orient.pos.x,shape2.orient.pos.y,Globals::Game.getCurrentZ()},
                       {shape2.orient.pos.x + cos(shape2.orient.rotation - M_PI/2)*100,shape2.orient.pos.y + sin(shape2.orient.rotation - M_PI/2)*100,Globals::Game.getCurrentZ()},
                       RED
                       );
            break;
        }
    case Player::State::PORTALLING:
        {
            DrawSphere(shape2.orient.getPos3(),GetDimen(shape2).x/2.0,YELLOW);
            break;
        }
    case Player::State::WALKING:
        if ( owner.getFreeFallDuration()> 5)
        {
            suggestButtonPress(owner.getShape(),"Z");
        }
        if (owner.holding.lock().get())
        {
            DrawArrow3D(toVector3(shape2.orient.pos),
                       toVector3(shape2.orient.pos + Vector2Normalize(mousePos - shape2.orient.pos)*owner.get_power()*5),RED,5);
        }
        sprite = Globals::Game.Sprites.getSprite(Vector2LengthSqr(owner.forces.getForce(Forces::BOOSTING)) < 1 ? "guy.png" : "guy_boosting.png");
        TextureRenderer::render(shape2,color);
        break;
    default:
        break;
    }

    #ifdef ENABLE_MODIFY_TERRAIN
        DrawLine3D(toVector3(owner.getPos()),toVector3(mousePos),RED,10);
        DrawSphere(toVector3(mousePos),10,RED);
    #endif

    Debug::debugForces(owner);
}

bool Player::isTangible()
{
    return tangible && state != PORTALLING;
}

Player::Player(const Vector2& pos_) : Object({pos_},std::make_tuple(std::ref(*this),PLAYER_DIMEN,PLAYER_DIMEN),std::make_tuple(std::ref(*this)))
{
    renderer.setSprite(Globals::Game.Sprites.getSprite("guy.png"));
    gravRadius = 1.5*BASE_GRAVITY_RADIUS;
}

void Player::update(Terrain& terrain)
{
    if (state != DEAD)
    {
        handleControls();
        Object::applyForces(terrain);
        forces.addFriction(AIR_FRICTION,Forces::BOOSTING); //reapply boosting friction because boosting gets slightly more friction

        if (onGround)
        {
            forces.setForce({0,0},Forces::GRAVITY); //player specifically should not bounce at all
            forces.setForce({0,0},Forces::JUMP);
            
            Object::adjustAngle(terrain);
            Object::stayOnGround(terrain);

            boosted = false;
        }

        if (Globals::DEBUG)
        {
            if (onGround)
            {
                //Object::stayOnGround(terrain);
                tint = WHITE;
            }
            else if (getFreeFallDuration() > 0)
            {
                tint = BLUE;
            }
            else
            {
                tint = RED;
            }
        }

        if (terrain.isBlockType(getShape(),LAVA) && state != PORTALLING)
        {
            setDead(true);
        }
        else if (onGround)
        {
            #ifndef ENABLE_FUEL
            saveResetState();
            #endif
        }
        else if (faceGravity)
        {
            Vector2 grav = forces.getForce(Forces::GRAVITY);
            Vector2 invert = {grav.y,grav.x*-1};
            float gravAngle = atan2(invert.y,invert.x);
            orient.rotation += lerpAngle(orient.rotation,gravAngle,.1);
        }

        #ifdef ENABLE_FUEL
            if (fuel <= 0)
            {
                setDead(true);
            }
        #endif

        if (PhysicsBody* ptr = getHolding())
        {
            Orient o = ptr->getOrient();
            o.pos = (getPos() + orient.getNormal()*(-collider.height/2 - GetDimen(ptr->getShape()).y/2)*.9);
            o.rotation = orient.rotation;
            ptr->setOrient(o);
            ptr->set_followGravity(false);
        }

    }
}

void Player::addKey(Key::KeyVal val)
{
    keys.insert(val);
}

void Player::handleControls()
{
    bool leftRight = (IsKeyDown(KEY_A) || IsKeyDown(KEY_D));
    bool downGrav = (Globals::Game.terrain.get_gravityMode() == GlobalTerrain::DOWN);
    switch (state)
    {
    case WALKING:
        {
            if (leftRight)
            {
                float maxSpeed = !onGround ?
                                    Globals::Game.terrain.get_gravityMode() == GlobalTerrain::DOWN ?
                                        3 :
                                        PLAYER_MAX_AIR_SPEED :
                                    PLAYER_MAX_SPEED;
                if (onGround) //update facing, but only on ground
                {
                    //on ground, we can turn on a dime
                    orient.facing = IsKeyDown(KEY_D);
                    speed = (abs(speed) + PLAYER_GROUND_ACCEL);
                }
                else if (downGrav)
                {
                    orient.facing = IsKeyDown(KEY_D);
                    speed += PLAYER_GROUND_ACCEL*0.5;
                }
                else //but in the air, we have to reverse our momentum incrementally
                {
                    float ratio = 1;//std::max(0.0f,1 - static_cast<float>(Globals::getCurrentFrame() - launchTime)/PLAYER_AIR_ACCEL_TIME);
                    speed += PLAYER_AIR_ACCEL*(2*((orient.facing && IsKeyDown(KEY_D)) || (!orient.facing && IsKeyDown(KEY_A))) - 1)*ratio;
                }
                speed = Clamp(speed,-maxSpeed,maxSpeed);//prevent speed from exceeding maximum

            }
            if (IsKeyPressed(KEY_SPACE) && onGround)
            {
                float jumpMag = -7;
                Vector2 jump = IsKeyDown(KEY_LEFT_CONTROL) && !holding.lock().get() ?
                                    orient.getNormal()*-5 + orient.getFacingVector()*6 :
                                    orient.getNormal()*jumpMag;
                orient.pos.y += jump.y;
                orient.pos.x += jump.x;
                forces.setForce(jump,Forces::JUMP);
                //faceGravity = IsKeyDown(KEY_LEFT_CONTROL); 

                //set_wasOnGround(true);
                //set_onGround(false);
                launchTime = Globals::getCurrentFrame();
            }
            if (PhysicsBody* body = holding.lock().get())
            {
                Vector2 mousePos = screenToWorld(GetMousePosition(),Globals::Game.getCamera(),Globals::Game.getCurrentZ());

                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
                {
                    power = std::min(power + 2,PLAYER_MAX_POWER);

                }
                else if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && power > 0)
                {
                    //Debug::togglePaused();
                    body->set_onGround(false);
                    body->set_followGravity(true);
                    body->getForces().addFriction(0);
                    body->getForces().addForce(Vector2Normalize(mousePos - orient.pos)*(10 + power/10.0f),Forces::THROW);
                    holding.reset();
                    power = 0;
                }
            }
            else //logic for when you are not holding something
            {
                Vector2 mouseWorldPos = screenToWorld(GetMousePosition(),Globals::Game.getCamera(),Globals::Game.getCurrentZ());
                Terrain* terrain = Globals::Game.getCurrentTerrain();
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
                {
                    #ifdef ENABLE_MODIFY_TERRAIN
                        if (terrain)
                        {
                            Vector2 surfacePoint = terrain->lineBlockIntersect(getPos(),mouseWorldPos,false);
                            int blocks = 0;
                            terrain->forEachPos([&blocks,terrain](const Vector2& pos)
                            {
                                if (terrain->blockExists(pos))
                                {
                                    blocks++;
                                }
                            },surfacePoint,PLAYER_DIG_RADIUS);
                            terrain->remove(surfacePoint,PLAYER_DIG_RADIUS);

                            material += blocks;
                        }
                    #endif
                }
                else if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
                {
                    if (onGround && terrain)
                    {
                        #ifdef ENABLE_MODIFY_TERRAIN
                            terrain->generatePlanet(mouseWorldPos,PLAYER_DIG_RADIUS,BROWN);
                        #endif
                    }
                    else if (!boosted)
                    {
                        forces.addFriction(0);
                        speed = 0;

                        Vector2 direction = Vector2Normalize(mouseWorldPos - getPos());
                        boosted = true;

                        forces.addForce(direction*8,Forces::BOOSTING);  
                        #ifdef ENABLE_FUEL
                            fuel -= 1;
                        #endif

                        Sequences::add(false,[pos = orient.pos + orient.getNormal()*GetDimen(getShape()).y,rot=orient.rotation](int count){
                                    DrawSprite3D(Globals::Game.Sprites.getSprite("mid-air-boost.png"),
                                                    Rectangle(pos.x,pos.y,40,20),rot,Color(255,255,255,255-255*count/10.0));

                                            return count >= 10;
                                    });
                    }

                }
            }
        }
        break;
    case CHARGING:
        {
            if (IsKeyDown(KEY_SPACE))
            {
                power = Clamp(power + 1,0,PLAYER_MAX_POWER);
            }
            else if (IsKeyReleased(KEY_SPACE))
            {
                orient.rotation += aimAngle;
                resetState.orient = orient;
                resetState.keys = keys;
                forces.addForce(orient.getNormal()*-12*(1 + power/PLAYER_MAX_POWER),Forces::JUMP);
                power = 0;
                aimAngle = 0;
                setState(WALKING);
            }
            else
            {
                power = 0;
            }
            if (leftRight)
            {
                aimAngle = Clamp(aimAngle + 0.01*(this->orient.facing*2 - 1),- M_PI/4, M_PI/4);
            }

        }
    break;
    default:
        break;
    }
    if (((!leftRight) || !onGround || state == CHARGING))
    {
        speed = trunc(speed*(onGround ? GROUND_FRICTION : AIR_FRICTION),3); //apply friction, which is different than normal force friction applied to all objects
    }

    #ifdef ENABLE_FUEL
        if (abs(speed) > 0 && leftRight)
        {
            fuel -= std::min(abs(speed),1.0f);
        }
    #endif

    forces.setForce(orient.getFacingVector()*speed,Forces::MOVE);  

    if (IsKeyDown(KEY_Z))
    {
        dying += 1;
        if (dying >= 100)
        {
            setDead(true);
            dying = 0;
        }
    }
    else
    {
        dying = std::max(dying - std::max(2.0,dying*0.1),0.0);
    }
   // std::cout << forces.getForce(Forces::MOVE) << "\n";
}

void Player::setState(State newState)
{

    state = newState;

}

void Player::saveResetState()
{
    resetState.restoreThese.clear();
    resetState.orient = getOrient();
}

void Player::addResetObject(PhysicsBody& body)
{
    resetState.restoreThese.push_back({body.shared_from_this(),body.getOrient()});
}

void Player::resetPlayer()
{

    if (PhysicsBody* ptr = holding.lock().get())
    {
        ptr->set_followGravity(true);
    }
    holding.reset(); //drop what we're holding
    setDead(false);
    setState(DEAD);

    #ifdef ENABLE_FUEL
        fuel = MAX_PLAYER_FUEL;
    #endif

    tangible = false;
        Sequences::add(false,[start=GetTime(),rect=Rectangle(getPos().x, getPos().y, 500, 500)](int frames){
                       const Anime* a = Globals::Game.Sprites.getAnime("death.png");
                       if (a)
                       {
                            DrawAnime3D(a->spritesheet,start,a->info,rect,Globals::Game.getCurrentZ());
                            return frames > a->info.horizFrames*a->info.vertFrames/a->info.speed;
                       }
                        return frames >= 60;
                       })->add([this](int frames){

                        forces.addFriction(0);
                        std::for_each(resetState.restoreThese.begin(),resetState.restoreThese.end(),[](const RestoreObject& restore){

                                      if (restore.ptr.get())
                                      {
                                            restore.ptr->setDead(false);
                                            restore.ptr->setOrient(restore.orient);
                                            restore.ptr->onRestore();
                                            Globals::Game.addObject(restore.ptr);
                                      }

                                      });
                        resetState.restoreThese.clear();
                        orient = resetState.orient;

                        setState(WALKING);
                        tangible = true;
                       return true;
                       });
}

void Player::setHolding(PhysicsBody& obj)
{
    std::shared_ptr<PhysicsBody> ptr = obj.shared_from_this();
    if (ptr.get())
    {
        holding = ptr;
    }
}

PhysicsBody* Player::getHolding()
{
    return holding.lock().get();
}

void Player::setLayer(LayerType layer)
{
    PhysicsBody::setLayer(layer);
    if (PhysicsBody* holding = getHolding())
    {
        Globals::Game.addObject(holding->shared_from_this(),layer);
        holding->setLayer(layer);
    }
}