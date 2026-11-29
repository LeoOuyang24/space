#include <iostream>
#define _USE_MATH_DEFINES
#include <math.h>

#include "../headers/resources_math.h"
#include "../headers/game.h"

float trunc(float x, int places)
{
    return static_cast<int>(x*pow(10,places))/pow(10,places);
}

Vector2 trunc(const Vector2& p, int places)
{
    return {trunc(p.x,places),trunc(p.y,places)};
}

float lerpAngle(float start, float end, float ratio)
{
    start = fmod(start,M_PI*2);
    end = fmod(end,M_PI*2);

    return (end - start+ 2*M_PI*(abs(end - start) > M_PI)*(start > M_PI/2 ? 1 : -1))*ratio;
}

std::ostream& operator<<(std::ostream &os,const Vector2& vec)
{
    os << vec.x << " " << vec.y;
    return os;
}
std::ostream& operator<<(std::ostream &os,const Vector3& vec)
{
    os << vec.x << " " << vec.y << " " << vec.z;
    return os;
}


Vector2 rotatePoint(const Vector2& p, const Vector2& rotateAround, float angle)
{
    return Vector2Rotate(p - rotateAround, angle) + rotateAround;
}

Vector2 screenToWorld(const Vector2& screenPoint, const Camera3D& camera, float z)
{
    Vector2 screenDimen = GetScreenDimen();
    float ratio = tan(camera.fovy/2*DEG2RAD)*(z - camera.position.z)*2/(std::min(screenDimen.x,screenDimen.y));
   return (screenPoint - Vector2(screenDimen.x/2,screenDimen.y/2))*Vector2(ratio,ratio) + Vector2(camera.position.x,camera.position.y);
}

PossiblePoint segmentIntersect(const Vector2& a1, const Vector2& a2, const Vector2& b1, const Vector2& b2)
{

    Vector2 v0 = a2 - a1;
    Vector2 v1 = b2 - b1;

    float det = v1.x * v0.y - v0.x*v1.y;
    if (det == 0) //if determinant is 0, lines are parallel
    {
        if (a1.x == a2.x && b1.x == a1.x && //both are coincident, vertical lines
            ((std::max(a1.y,a2.y) >= std::min(b1.y,b2.y) && std::min(b1.y,b2.y) >= std::min(a1.y,a2.y)) ||
            (std::max(b1.y,b2.y) >= std::min(a1.y,a2.y) && std::min(a1.y,a2.y) >= std::min(b1.y,b2.y))))
        {
            return {true,std::max(std::min(b1.y,b2.y),std::min(a1.y,a2.y))}; //return 2nd lowest point, which since there is an intersection, must be on both lines
        }
        else if (a1.y == b1.y)//non-vertical lines
        {
            float r1 = (b1.x - a1.x)/(v0.x); //r1*v0.x + a1.x = b1.x;
            float r2 = (b2.x - a1.x)/(v0.x); //r2*v1.x + a1.x = b2.x;
            //std::cout << a1.x << " " << a2.x << " " << b1.x << " " << b2.x << " " << "\n";

            //if either r1 or r2 are between 0 and 1, then the lines are coincident and there is an intersection between the segments
            if ((r1 >= 0 && r1 <= 1))
            {
                return {true, v0*r1 + a1};
            }
            else if (r2 >= 0 && r2 <= 1)
            {
                return {true, v0*r2 + a1};
            }
        }
        return {false,a2};
    }

    //https://stackoverflow.com/questions/4977491/determining-if-two-line-segments-intersect/4977569#4977569
    float b = ((a1.x - b1.x)*v0.y - (a1.y - b1.y)*v0.x)/det;
    float a = ((a1.x - b1.x)*v1.y - (a1.y - b1.y)*v1.x)/det;

    if (a >= 0 && a <= 1 && b >= 0 && b <= 1)
    {

        return {true, (a2 - a1)*a + a1};
    }
    else
    {
        return {false,a2};
    }

}

PossiblePoint segmentIntersectRect(const Vector2& a1, const Vector2& a2, const Rectangle& rect, float rotation)
{
    Vector2 points[4] =  {
            Vector2(rect.x,rect.y),
            Vector2(rect.x + rect.width, rect.y),
            Vector2(rect.x + rect.width, rect.y + rect.height),
            Vector2(rect.x,rect.y + rect.height)
            };


    Vector2 adj1 = rotatePoint(a1,{rect.x + rect.width/2,rect.y + rect.height/2},-rotation);
    Vector2 adj2 = rotatePoint(a2,{rect.x + rect.width/2,rect.y + rect.height/2},-rotation);

    PossiblePoint answer = {false,a2};

    float current = Vector2DistanceSqr(a1,a2);

    for (int i = 0; i < 4; i ++)
    {
        //DrawLine(points[i].x,points[i].y,points[(i + 1)%4].x,points[(i + 1)%4].y,Color{255,0,0,255});
        PossiblePoint p = segmentIntersect(adj1,adj2,points[i],points[(i + 1)%4]);

        if (Vector2DistanceSqr(p.pos,adj1) < current) //we actually don't even have to check if the position exists, since segmentIntersect returns adj2 if there is no intersection
        {
            answer = p;
            current = Vector2DistanceSqr(p.pos,adj1);
        }
    }

    answer.pos = rotatePoint(answer.pos,{rect.x + rect.width/2,rect.y + rect.height/2},rotation);
    return answer;
}

PossiblePoint segmentIntersectTriangle(const Vector2& a1, const Vector2& a2, const Vector2& t1, const Vector2& t2, const Vector2& t3)
{
    PossiblePoint answer = segmentIntersect(a1,a2,t1,t2);
    if (!answer.exists)
    {
        answer = segmentIntersect(a1,a2,t2,t3);
        if (!answer.exists)
        {
            answer = segmentIntersect(a1,a2,t3,t1);
        }
    }
    return answer;
}

PossiblePoint segmentIntersectCircle(const Vector2& a1, const Vector2& a2, const Vector2& center, float radius)
{
    //maybe not the best way, but an easy to visualize way to calculate line segment to cirlce intersection is to rotate the segment
    //around the circle, so that it is flat at an angle of 0.
    //From there it is trivial to calculate the point closest to a1 that is on the circle (if there is one)

    //idiot test, check if starting point is in the circle
    if (Vector2DistanceSqr(a1,center) <= radius*radius)
    {
        return {true,a1};
    }

    float angle = atan2(a2.y - a1.y, a2.x - a1.x);
    Vector2 r1 = rotatePoint(a1,center,-angle);
    Vector2 r2 = rotatePoint(a2,center,-angle);

    if (abs(r1.y - center.y) > radius || center.x  > std::max(r2.x,r1.x) + radius*2 || center.x < std::min(r2.x,r1.x) - radius*2) //if after rotation circle is too far away, it's cooked
    {
        return {false,a2};
    }

    //otherwise calculate the point
    //this is the point post intersection, it is in line with r1 and r2 so the y is trivial.
    //the rest is pythagoras
    //One small caveat is that if r1 is on the right of r2, we have to move to the right as opposed to the left (add instead of subtract)
    Vector2 intersect = Vector2(center.x - sqrt(radius*radius - pow(center.y - r1.y,2))*(2*(r2.x > r1.x) - 1),r1.y);
    //rotate back around before returning
    return {true,rotatePoint(intersect,center,angle)};


}

Vector3 toVector3(const Vector2& vector2)
{
    return toVector3(vector2,Globals::Game.getCurrentZ());
}

Vector3 toVector3(const Vector2& vector2, float z)
{
    return {vector2.x,vector2.y,z};
}


Vector2 toVector2(const Vector3& vector3)
{
    return {vector3.x,vector3.y};
}

float ellipseRadius(float radians, float horizRadius, float vertRadius)
{
    if (horizRadius == 0 && vertRadius == 0)
    {
        return 0;
    }

    return (horizRadius*vertRadius)/(sqrt(pow(vertRadius*cos(radians),2) + pow(horizRadius*sin(radians),2))); 

}