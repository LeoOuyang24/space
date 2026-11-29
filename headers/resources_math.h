#ifndef RESOURCES_MATH_H_INCLUDED
#define RESOURCES_MATH_H_INCLUDED

#include <utility>
#include <iostream>

#define _USE_MATH_DEFINES
#include <math.h>

#include <raylib.h>


//generic math functions I use


//round "x" to "places" decimal places
float trunc(float x, int places);
Vector2 trunc(const Vector2& p, int places);

//given two angles, lerps them accounting for the weird wrap around between positive and negative PI
float lerpAngle(float start, float end, float ratio);

template<typename T>
T lerp(T a, T b, float amount)
{
    return a + (b - a)*std::min(std::max(0.0f,amount),1.0f);
}

struct PossiblePoint //a point that may not exist
{
    bool exists = false;
    Vector2 pos = {0,0};
};

std::ostream& operator<<(std::ostream &os,const Vector2& vec);
std::ostream& operator<<(std::ostream &os,const Vector3& vec);


Vector2 rotatePoint(const Vector2& p, const Vector2& rotateAround, float angle);

//converts a 2d point on the screen to a point in a 3d world at the desired "z" value
Vector2 screenToWorld(const Vector2& screenPoint, const Camera3D& camera,  float z);

PossiblePoint segmentIntersect(const Vector2& a1, const Vector2& a2, const Vector2& b1, const Vector2& b2); //returns the point of intersection between two lines, "a2" if there is no intersection
PossiblePoint segmentIntersectRect(const Vector2& a1, const Vector2& a2, const Rectangle& rect,float rotation); //returns the point closest to a1 that is on the rect
PossiblePoint segmentIntersectTriangle(const Vector2& a1, const Vector2& a2, const Vector2& t1, const Vector2& t2, const Vector2& t3);
PossiblePoint segmentIntersectCircle(const Vector2& a1, const Vector2& a2, const Vector2& center, float radius); //returns point closest to a1 that is on the circle

Vector3 toVector3(const Vector2& vector2);
Vector3 toVector3(const Vector2& vector2, float z);
Vector2 toVector2(const Vector3& vector3);

/**
 * @brief Given an angle on an ellipse, returns the radius. 0 if the ellipse has radians of 0
 * 
 * @param radians, angle (in radians) along the ellipse. 0 is directly to the right.
 * @param horizRadius, radius along the x axis
 * @param vertRadius, radius along the y axis
 * @return float 
 */
float ellipseRadius(float radians, float horizRadius, float vertRadius);

template<typename T>
concept has_y = requires { &T::y; };

template<typename T>
concept has_z = requires { &T::z; };

template<typename T>
concept has_a = requires { &T::a; };

//assigns different dimension vectors to each other
// example: Vector2 can now be assigned to a Vector3, setting only the x and y fields
template<typename Vector, typename OtherVector>
void assignVector(Vector& v, const OtherVector& o)
{
    v.x = o.x;

    if constexpr (has_y<Vector> && has_y<OtherVector>)
    {
        v.y = o.y;
    }

    if constexpr (has_z<Vector> && has_z<OtherVector>)
    {
        v.z = o.z;
    }

    if constexpr (has_a<Vector> && has_a<OtherVector>)
    {
        v.a = o.a;
    }
}


#endif // RESOURCES_MATH_H_INCLUDED
