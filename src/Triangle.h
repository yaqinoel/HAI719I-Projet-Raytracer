#ifndef TRIANGLE_H
#define TRIANGLE_H
#include "Vec3.h"
#include "Ray.h"
#include "Plane.h"

struct RayTriangleIntersection{
    bool intersectionExists;
    float t;
    float w0,w1,w2;
    float u,v;
    unsigned int tIndex;
    Vec3 intersection;
    Vec3 normal;
};

class Triangle {
private:
    Vec3 m_c[3] , m_normal;
    float area;
public:
    Triangle() {}
    Triangle( Vec3 const & c0 , Vec3 const & c1 , Vec3 const & c2 ) {
        m_c[0] = c0;
        m_c[1] = c1;
        m_c[2] = c2;
        updateAreaAndNormal();
    }
    void updateAreaAndNormal() {
        Vec3 nNotNormalized = Vec3::cross( m_c[1] - m_c[0] , m_c[2] - m_c[0] );
        float norm = nNotNormalized.length();
        m_normal = nNotNormalized / norm;
        area = norm / 2.f;
    }
    void setC0( Vec3 const & c0 ) { m_c[0] = c0; } // remember to update the area and normal afterwards!
    void setC1( Vec3 const & c1 ) { m_c[1] = c1; } // remember to update the area and normal afterwards!
    void setC2( Vec3 const & c2 ) { m_c[2] = c2; } // remember to update the area and normal afterwards!
    Vec3 const & normal() const { return m_normal; }
    Vec3 projectOnSupportPlane( Vec3 const & p ) const {
        Vec3 result;
        //TODO completer
        return result;
    }
    float squareDistanceToSupportPlane( Vec3 const & p ) const {
        float result;
        //TODO completer
        return result;
    }
    float distanceToSupportPlane( Vec3 const & p ) const { return sqrt( squareDistanceToSupportPlane(p) ); }

    bool isParallelTo( Line const & L ) const {
        bool result;
        //TODO completer
        float dotObj = Vec3::dot(L.direction(), m_normal);
        return std::abs(dotObj) < 0.0000001f;
    }
    Vec3 getIntersectionPointWithSupportPlane( Line const & L ) const {
        // you should check first that the line is not parallel to the plane!
        Vec3 result;
        //TODO completer
        Vec3 D = L.direction();
            Vec3 O = L.origin();
            float denominator = Vec3::dot(D, m_normal);
            float t = Vec3::dot(m_c[0] - O, m_normal) / denominator;
            return O + t * D;
        return result;
    }
    void computeBarycentricCoordinates( Vec3 const & p , float & u0 , float & u1 , float & u2 ) const {
        //TODO Complete
        Vec3 areaVec0 = Vec3::cross(m_c[1] - p, m_c[2] - p);
        Vec3 areaVec1 = Vec3::cross(m_c[2] - p, m_c[0] - p);
        Vec3 areaVec2 = Vec3::cross(m_c[0] - p, m_c[1] - p);
        float totalDoubleArea = 2.f * area;
        u0 = Vec3::dot(areaVec0, m_normal) / totalDoubleArea;
        u1 = Vec3::dot(areaVec1, m_normal) / totalDoubleArea;
        u2 = Vec3::dot(areaVec2, m_normal) / totalDoubleArea;
    }

    RayTriangleIntersection getIntersection( Ray const & ray ) const {
        RayTriangleIntersection result;
        result.intersectionExists = false;
        // 检查光线是否与三角形平行
        if (isParallelTo(ray)) {
            return result;
        }

        // 检查三角形是否在光线前面
        Vec3 intersectionPoint = getIntersectionPointWithSupportPlane(ray);
        Vec3 vectorFromOrigin = intersectionPoint - ray.origin();
        float t = Vec3::dot(vectorFromOrigin, ray.direction());

        if (t < 0.000001f) {
            return result;
        }
        
        // 计算交点的重心坐标
        float w0, w1, w2;
        computeBarycentricCoordinates(intersectionPoint, w0, w1, w2);

        // 通过重心坐标判断交点是否在三角形内
        if (w0 >= 0.f && w0 <= 1.f &&
            w1 >= 0.f && w1 <= 1.f &&
            w2 >= 0.f && w2 <= 1.f) {
            result.intersectionExists = true;
            result.intersection = intersectionPoint;
            result.t = t;
            result.normal = m_normal;
            result.w0 = w0;
            result.w1 = w1;
            result.w2 = w2;
            return result;
        }

        return result;
    }
};
#endif
