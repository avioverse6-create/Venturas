#pragma once
#include <cmath>
namespace venturas {
struct Vec3 {
 float x{0},y{0},z{0};
 Vec3 operator+(const Vec3&r)const{return{x+r.x,y+r.y,z+r.z};}
 Vec3 operator-(const Vec3&r)const{return{x-r.x,y-r.y,z-r.z};}
 Vec3 operator*(float s)const{return{x*s,y*s,z*s};}
 Vec3& operator+=(const Vec3&r){x+=r.x;y+=r.y;z+=r.z;return *this;}
 float lengthSquared()const{return x*x+y*y+z*z;}
 float length()const{return std::sqrt(lengthSquared());}
};
inline Vec3 normalizedOrZero(Vec3 v){float l=v.length();return l>1e-5f?v*(1.0f/l):Vec3{};}
}
