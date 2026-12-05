#include "../headers/enemy.h"
#include "../headers/player.h"
#include "../headers/portal.h"

GrapplePoint::GrapplePoint()
{
    followGravity = false;
    collider.radius = 50;
    renderer.sprite = Globals::Game.Sprites.getSprite("grapple.png");
}

void GrapplePoint::update(Terrain& terrain)
{
    Object<CircleCollider,TextureRenderer,GrapplePoint>::update(terrain);
    Player* player = static_cast<Player*>(Globals::Game.getPlayer());

    if (Vector2DistanceSqr(screenToWorld(GetMousePosition(),Globals::Game.Camera.getCamera(),Globals::Game.getCurrentZ()),getPos()) <= collider.radius*collider.radius &&
        IsMouseButtonDown(MOUSE_LEFT_BUTTON) && 
        !ropeLength
        )
    {
        ropeLength = Vector2Length(getPos() - player->getPos());
        Vector2 ropeForce = getPos() - player->getPos();
        player->grapplePoint = getPos();
        Vector2 total = player->forces.getTotalForce();
        player->forces.addFriction(0,Forces::GRAVITY);
        //player->forces.setForce(Vector2{ropeForce.y*-1,ropeForce.x}*Vector2Length(total),Forces::SWINGING);
    }
    if (ropeLength && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        Debug::addDeferRender([swingForce = player->forces.getForce(Forces::SWINGING),playerPos=player->getPos(),pos=getPos()](){
            DrawLine3D(toVector3(pos),toVector3(playerPos),RED,3);
            DrawLine3D(toVector3(playerPos), toVector3(playerPos + swingForce*50), PINK, 5);
        });
        Vector2 ropeForce = getPos() - player->getPos();
        Vector2 grav = player->forces.getForce(Forces::GRAVITY);

        Vector2 projRope = Vector2DotProduct(ropeForce,grav)/Vector2DotProduct(ropeForce,ropeForce)*ropeForce;
        //player->forces.addForce(Vector2Normalize(grav - projRope)*GlobalTerrain::GRAVITY_CONSTANT,Forces::SWINGING);
        player->forces.addForce(projRope*-1,Forces::GRAVITY);
        //player->forces.addFriction(0,Forces::GRAVITY);
        player->orient.rotation = atan2(ropeForce.x,ropeForce.y*-1);
        player->setPos(getPos() - Vector2Normalize(ropeForce)*ropeLength);
       
    }
    else if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        ropeLength = 0;
        player->grapplePoint = {};
    }
}

void GrabPoint::update(Terrain& terrain)
{
    Player* player = static_cast<Player*>(Globals::Game.getPlayer());

    if (Vector2DistanceSqr(screenToWorld(GetMousePosition(),Globals::Game.Camera.getCamera(),Globals::Game.getCurrentZ()),getPos()) <= collider.radius*collider.radius &&
        IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        grabbed = true;
    }   
    else if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
    {
        grabbed = false;
    }
    if (grabbed)
    {
        player->forces.addForce(Vector2Normalize(getPos() - player->getPos()),Forces::SWINGING);
    }

    Object<CircleCollider,TextureRenderer,GrabPoint>::update(terrain);
}

void GrabPoint::render()
{
    if (grabbed)
    {
        Player* player = static_cast<Player*>(Globals::Game.getPlayer());
        DrawLine3D(toVector3(player->getPos()),toVector3(getPos()),RED,3);
    }   
    Object::render();
}

void LaserBeamEnemy::render()
{

    renderer.render(Object<RectCollider,TextureRenderer,LaserBeamEnemy>::getShape(),tint);

    Shape laser = getShape();

        DrawLine3D(toVector3(getPos()),
               toVector3(getPos() + Vector2(cos(orient.rotation),sin(orient.rotation))*laser.collider.dimens.x),
               RED,laser.collider.dimens.y);


    /*DrawSprite3D(laserBeam.texture,
                 Rectangle(laser.orient.pos.x,laser.orient.pos.y,laser.collider.dimens.x,laser.collider.dimens.y),
                 orient.rotation);*/
    //DrawSphere(toVector3(laser.orient.pos),10,BLACK);
}

void LaserBeamEnemy::update(Terrain& t)
{
    //Object<RectCollider,TextureRenderer,LaserBeamEnemy>::update(t);

    orient.rotation = (func == SINE ?
                        startingRot*DEG2RAD + arc/2*DEG2RAD*(sin(GetTime())) :
                        fmod(startingRot*DEG2RAD + GetTime(),std::max(1.0f,arc*DEG2RAD))
                        );
    setPos(movement(orient,orient.getStartingPos()));
   // orient.rotation += 0.01;

}

Shape LaserBeamEnemy::getShape() const
{
    Vector2 endPos = Globals::Game.getCurrentTerrain()->lineBlockIntersect(orient.pos,
                                                      orient.pos + Vector2(cos(orient.rotation),sin(orient.rotation))*beamLength,
                                                      true);

    Shape shape = {RECT,{(endPos + orient.pos)*0.5,orient.layer,orient.rotation},ShapeCollider(Vector2(Vector2Distance(endPos,getPos()),10))};
    return shape;
}

void LaserBeamEnemy::collideWith(PhysicsBody& other)
{
    if (&other == Globals::Game.getPlayer())
    {
        Globals::Game.getPlayer()->setDead(true);
    }
}

void Disintegrate::collideWith(PhysicsBody& other)
{
    CircleTerrain::collideWith(other);
    if (start == 0 || getDisintegratedState() == 1)
    {
        start = GetTime();
    }
}

bool Disintegrate::isTangible()
{
    return getDisintegratedState() > 0;
}

void Disintegrate::render()
{
    tint.a = getDisintegratedState()*255;
    CircleTerrain::render();
}

float Disintegrate::getDisintegratedState()
{
    if (start != 0)
    {
        float duration = GetTime() - start;
        if (duration >= TOTAL_DURATION) //we have reconstituted
        {
            return 1; 
        }
        else if (duration > DISINTEGRATE_TIME) //we have disintegrated and not reconstituted
        {
            return 0;
        }
        else //in the proces of disintegrating
        {
            return 1 - duration/DISINTEGRATE_TIME; 
        }
    }
    return 1; //havent' even begun disintegrating yet
}

std::string Disintegrate::serialize()
{
    return Factory<Disintegrate>::Base::serialize(*this);
}

/*Shape GravityStream::getShape() const
{
    return {ShapeType::RECT,getOrient(),Vector2{std::max(abs(gravDir.x)*10,100.0f),std::max(abs(gravDir.y)*10,100.0f)}};
}*/

void GravityStream::onDeserialize()
{
    Vector2 pos = getPos();
    Vector2 endpoint = Globals::Game.terrain.getTerrain(orient.layer)->lineBlockIntersect(pos,pos + gravDir*(Terrain::MAX_TERRAIN_SIZE),false);
    endpoint.x = Clamp(endpoint.x,0,Terrain::MAX_TERRAIN_SIZE);
    endpoint.y = Clamp(endpoint.y,0,Terrain::MAX_TERRAIN_SIZE);
    
    collider.width = Vector2Distance(endpoint,pos);
    collider.height = 200;

    setOrient({(pos + endpoint)*0.5,orient.layer,atan2(endpoint.y - pos.y, endpoint.x - pos.x)});
}

void GravityStream::collideWith(PhysicsBody& other)
{
    if (other.get_followGravity())
    {
        other.getForces().addForce(gravDir,Forces::ENEMY);

    }
}

void GravityStream::render()
{
    int horizComponent = gravDir.x ? gravDir.x/abs(gravDir.x) : 0; //1 if gravDir.x > 0, 0 if gravDir.x == 0, -1 if gravDir.x < 0
    int vertComponent = gravDir.y ? gravDir.y/abs(gravDir.y) : 0; //1 if gravDir.y > 0, 0 if gravDir.y == 0, -1 if gravDir.y < 0
    tint = Color{static_cast<unsigned char>(horizComponent*255/2.0f + 255/2.0f),static_cast<unsigned char>(vertComponent*255/2.0f + 255/2.0f),0,255};
    Object::render();
}

void PushBot::update(Terrain& t)
{
    Object::update(t);
   // std::cout << getPos() << "\n";
    //std::cout << GetTime() - time << " " << onGround << "\n";
    forces.setForce(orient.getFacingVector(),Forces::MOVE);
}


void PushBot::onCollide(PhysicsBody& other)
{
    if (other.get_followGravity())
    {
        other.forces.addForce(Vector2Normalize(other.getPos()-getPos()),Forces::ENEMY);
        other.forces.setForce({},Forces::MOVE);
        Sequences::add(false,[pos=getPos(),radius=collider.width](int){
                       DrawCircle3D(toVector3(pos),radius,{},0,WHITE);return true;
                       });
    }
}

void LargePushBot::activate(int pushAmount)
{
    push = pushAmount;
}

void LargePushBot::update(Terrain& t)
{
    Object::update(t);
}

void LargePushBot::onCollide(PhysicsBody& other)
{
    /*
    //don't push the player
    if (&other != Globals::Game.getPlayer())
    {
        PushBot::onCollide(other);
    }

    if (other.getKeyVal() > 0)
    {
        other.setDead(true);
        Globals::Game.Camera.setCameraFollow(getPos() + Vector2(100,0),120)
            .add([this](int x ){
            
                setPos(getPos() + Vector2(10*pow(0.9,1 - x/50.0f),0));
            
        return x >= 100;})
            .add([](int x){
            Globals::Game.Camera.setCameraFollow(true,120);
            return true;
        });
    }*/
}

std::string LargePushBot::serialize()
{
    return Factory<LargePushBot>::Base::serialize(*this);
}

void GlowStone::onCollide(PhysicsBody& other)
{
    if (Vector2LengthSqr(forces.getForce(Forces::ENEMY)) > 0)
    {
        setDead(true);
        //Globals::Game.addObject(*(new Portal(getPos(),orient.layer,{2433,1020},0)),orient.layer);
        Globals::Game.addObject(*(new BigGear()),{getPos(),orient.layer});
        Sequences::add(false,[start=GetTime(),pos=getPos()](int frames){
                   const Anime* anime = Globals::Game.Sprites.getAnime("death.png");
                   DrawAnime3D(anime->spritesheet,start,anime->info,{pos.x,pos.y,500,500},Globals::Game.getCurrentZ(),0,GRAY);
                   return isAnimeDone(anime->info,frames);
                   });
    }
}

std::shared_ptr<Sequencer> CameraMoveRegion::transition;

void CameraMoveRegion::collideWith(PhysicsBody& other)
{
    if (&other == Globals::Game.getPlayer())
    {
        if (!wasActivated)
        {
            doTransition(Globals::Game.Camera.setCameraFollow(toVector3(getPos()) + cameraTarget,100));
        }
        activated = true;
    }

}

void CameraMoveRegion::update(Terrain& t)
{
    if (wasActivated && !activated)
    {
        doTransition(Globals::Game.Camera.setCameraFollow(true,100));
    }
    wasActivated = activated;
    activated = false;
}

void CameraMoveRegion::doTransition(Sequencer&& seq)
{
    //only way transition could be empty is if we are not currently transitioning
    if (!transition || transition->empty())
    {
        //if not transitioning, re-add it to the global Sequences
        transition = Sequences::add(false,std::move(seq));
    }
    else
    {
        //if we are mid-transition, clear it and update it to the new transition
        transition->clear();
        transition->add(seq);
    }
}

void AIStateTracker::addStates(const std::initializer_list<std::pair<std::string,AIState>>& newStates)
{
    for (auto pear : newStates)
    {
        states[pear.first] = pear.second;
    }
}

void AIStateTracker::setState(std::string newState, PhysicsBody& obj)
{
    if (states.find(newState) != states.end())
    {
        currentStateName = newState; 
        stateStart = GetTime(); 
        currentState = states[currentStateName](obj);
    }
    
    /*switch (currentState)
    {
        case IDLE:
        case CRAWLING:
            stateDuration = rand()%3 + 1;
            orient.facing = rand()%2;
            tint = (currentState == IDLE) ? WHITE : GREEN;
            break;
        case FLEEING:
            tint = BLUE;
            stateDuration = 0;
            break;
    }*/
}

void AIStateTracker::update(PhysicsBody& obj)
{
    if (states.find(currentStateName) != states.end() && currentState)
    {
        std::string nextStateName = currentState(obj,GetTime() - stateStart);
        if (nextStateName != currentStateName)
        {
            setState(nextStateName,obj);
            stateStart = GetTime();
        }
    }
}

AIUpdateFunc Hopper::HopperIdle(PhysicsBody& obj)
{
    obj.orient.facing = rand()%2;
    return [maxDur = rand()%3 + 1](PhysicsBody& body, double duration)
    {   
        if (duration >= maxDur)
        {
            return "crawling";
        }
        return "idle";
    };
}

AIUpdateFunc Hopper::HopperCrawling(PhysicsBody& obj)
{
    obj.orient.facing = rand()%2;
    return [](PhysicsBody& body, double duration)
    {
        if (body.get_onGround())
        {
            body.forces.addForce(body.orient.getNormal()*-2 + body.orient.getFacingVector()*5,Forces::JUMP);
            return "idle";
        }
        return "crawling";
    };
}

AIUpdateFunc Hopper::HopperFleeing(PhysicsBody& obj)
{
    static_cast<Hopper*>(&obj)->tired = GetTime();
    return ([playerPos = Globals::Game.getPlayer()->getPos()](PhysicsBody& body, double duration)
    {
        if (body.get_onGround())
        {
            Vector2 disp = (Vector2Normalize(playerPos - body.getPos()) + body.orient.getNormal())*0.5*sqrt(2);
            body.forces.addForce(disp*-8,Forces::JUMP); 
            return "idle";
        }
        return "fleeing";
    });
}

void Hopper::update(Terrain& t)
{
    if (GetTime() - tired >= 1 && onGround)
    {
        tired = 0;
    }
    if (Vector2DistanceSqr(Globals::Game.getPlayer()->getPos(),getPos()) < pow(100*Terrain::BLOCK_DIMEN,2) && !tired)
    {
        ai.setState("fleeing",*this);
    }
    ai.update(*this);
    Object::update(t);
}

AIUpdateFunc Crawler::CrawlerIdle(PhysicsBody& body)
{
    body.orient.facing = rand()%2;
    return [maxDur = rand()%2 + 1](PhysicsBody& body, double duration)
    {   
        if (duration >= maxDur)
        {
            return "crawling";
        }
        return "idle";
    };
}

AIUpdateFunc Crawler::CrawlerCrawling(PhysicsBody& obj)
{
    obj.orient.facing = rand()%2;
    return [totalDur = rand()%2 + 1](PhysicsBody& body, double duration)
    {
        if (body.get_onGround())
        {
            body.forces.addForce(body.orient.getFacingVector()*2,Forces::MOVE);
            return "crawling";
        }
        return duration >= totalDur ? "idle" : "crawling";
    };
}


AIUpdateFunc Crawler::CrawlerFlee(PhysicsBody&)
{

    return [](PhysicsBody& body, double duration)
    {
        Vector2 playerPos = Globals::Game.getPlayer()->getPos();
        double dist = Vector2DistanceSqr(playerPos,body.getPos());
        Vector2 disp = (playerPos - body.getPos())*1.0/dist;
        Vector2 facingVec = body.orient.getFacingVector();
        float proj = Vector2DotProduct(facingVec,disp)/Vector2DotProduct(facingVec,facingVec);

        Vector2 projected = disp*proj;

        Debug::addDeferRender([pos=body.getPos(),projected](){DrawSphere(toVector3(pos + projected*100),2,PURPLE);});
        if (proj < 0)
        {
            body.orient.facing = !body.orient.facing;
        }
        if (dist <= FLEE_RADIUS*FLEE_RADIUS)
        {
            body.forces.addForce(body.orient.getFacingVector()*-1,Forces::MOVE);
        }
        else if (dist > SEARCH_RADIUS*SEARCH_RADIUS)
        {
            return rand()%2 ? "crawling" : "idling";
        }
        return "fleeing";
    };
}

void Crawler::update(Terrain& t)
{
    if (Vector2DistanceSqr(Globals::Game.getPlayer()->getPos(),getPos()) <= SEARCH_RADIUS*SEARCH_RADIUS)
    {
        ai.setState("fleeing",*this);
    }
    ai.update(*this);
    Object::update(t);
}

Vector2 Vine::VineNode::getNextPos()
{
    float mag = getMaxDisp();
    Vector2 nextPos = getPos() + orient.getNormal()*mag*-1;
    if (!Vector2Equals(nextDisp,{}))
    {
        nextPos = getPos() + Vector2Normalize(nextDisp)*mag;
    }
    return nextPos;
}

void Vine::VineNode::interactWith(PhysicsBody& other)
{
    if (up.lock())
    {
        other.forces.addForce(Vector2Normalize(up.lock()->getPos() - other.getPos())*3,Forces::SWINGING); 
    }
}

void Vine::VineNode::collideWith(PhysicsBody& other)
{
    if (&other == Globals::Game.getPlayer())
    {
        nextDisp = getPos() - other.getPos();
    }
}

void Vine::VineNode::update(Terrain& t)
{
    if (auto nextPtr = up.lock())
    {
        Vector2 nextPos = getNextPos();
        nextDisp = {}; //reset nextDisp
        //nextPtr->setPos(nextPtr->getPos() + (nextPos - nextPtr->getPos())*.1f);
        nextPtr->forces.setForce((nextPos - nextPtr->getPos())*.1f,Forces::MOVE);

        nextPtr->setPos(getPos() + Vector2ClampValue(nextPtr->getPos() - getPos(),0,getMaxDisp()));

        Vector2 gravVector = nextPtr->forces.getForce(Forces::GRAVITY);
        Vector2 norm = orient.getNormal();
        nextPtr->forces.addForce(norm*Vector2DotProduct(gravVector,norm)/Vector2DotProduct(norm,norm)*-1,Forces::GRAVITY);
        nextPtr->orient.rotation = orient.rotation;
    }
    if (auto downPtr = down.lock())
    {
        Vector2 downPos = downPtr->getNextPos();
        //forces.addForce(Vector2Normalize(downPos - getPos())*.1f,Forces::MOVE);

    }
    //Vector2 moveForce = next->forces.getForce(Forces::MOVE);
    Object::update(t);
}

void Vine::onAdd()
{
    std::shared_ptr<VineNode> up;
    for (int i = 0; i < 1; i ++) //creates the vines from top to bottom
    {
        auto current = std::static_pointer_cast<VineNode>(Globals::Game.addObject(*(new VineNode()),orient));
        if (up)
        {
            up->setDown(current);
            current->setUp(up);
        }
        up = current;
    }
    dead = true;
}