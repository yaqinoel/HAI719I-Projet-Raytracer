#ifndef SQUARE_H
#define SQUARE_H
#include "Vec3.h"
#include <vector>
#include "Mesh.h"
#include <cmath>

struct RaySquareIntersection{
    bool intersectionExists;
    float t;
    float u,v;
    Vec3 intersection;
    Vec3 normal;
};


class Square : public Mesh {
public:
    Vec3 m_normal;
    Vec3 m_bottom_left;
    Vec3 m_right_vector;
    Vec3 m_up_vector;

    Square() : Mesh() {}
    Square(Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
           float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) : Mesh() {
        setQuad(bottomLeft, rightVector, upVector, width, height, uMin, uMax, vMin, vMax);
    }

    void setQuad( Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
                  float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) {
        m_right_vector = rightVector;
        m_up_vector = upVector;
        m_normal = Vec3::cross(rightVector , upVector);
        m_bottom_left = bottomLeft;

        m_normal.normalize();
        m_right_vector.normalize();
        m_up_vector.normalize();

        m_right_vector = m_right_vector*width;
        m_up_vector = m_up_vector*height;

        vertices.clear();
        vertices.resize(4);
        vertices[0].position = bottomLeft;                                      vertices[0].u = uMin; vertices[0].v = vMin;
        vertices[1].position = bottomLeft + m_right_vector;                     vertices[1].u = uMax; vertices[1].v = vMin;
        vertices[2].position = bottomLeft + m_right_vector + m_up_vector;       vertices[2].u = uMax; vertices[2].v = vMax;
        vertices[3].position = bottomLeft + m_up_vector;                        vertices[3].u = uMin; vertices[3].v = vMax;
        vertices[0].normal = vertices[1].normal = vertices[2].normal = vertices[3].normal = m_normal;
        triangles.clear();
        triangles.resize(2);
        triangles[0][0] = 0;
        triangles[0][1] = 1;
        triangles[0][2] = 2;
        triangles[1][0] = 0;
        triangles[1][1] = 2;
        triangles[1][2] = 3;
    }

    // 位移
    void translate(Vec3 translation){
        Mesh::translate(translation);
        m_bottom_left += translation;
    }

    // 缩放
    void scale(Vec3 rate){
        Mesh::scale(rate);
        m_right_vector = Vec3::compProduct(m_right_vector,rate);
        m_up_vector = Vec3::compProduct(m_up_vector,rate);
        m_bottom_left = Vec3::compProduct(m_bottom_left,rate);
    }

    // 旋转
    void rotate_x(float angle){
        Mesh::rotate_x(angle);
        float x_angle = angle * M_PI / 180.;
        Mat3 x_rotation(1., 0., 0.,
                        0., cos(x_angle), -sin(x_angle),
                        0., sin(x_angle), cos(x_angle));
        m_right_vector = x_rotation * m_right_vector;
        m_up_vector = x_rotation * m_up_vector;
        m_bottom_left = x_rotation * m_bottom_left;
        m_normal = x_rotation * m_normal;
    }

    void rotate_y(float angle){
        Mesh::rotate_y(angle);
        float y_angle = angle * M_PI / 180.;
        Mat3 y_rotation(cos(y_angle), 0., sin(y_angle),
                        0., 1., 0.,
                        -sin(y_angle), 0., cos(y_angle));

        m_right_vector = y_rotation * m_right_vector;
        m_up_vector = y_rotation * m_up_vector;
        m_bottom_left = y_rotation * m_bottom_left;
        m_normal = y_rotation * m_normal;

    }

    void rotate_z(float angle){
        Mesh::rotate_z(angle);
        float z_angle = angle * M_PI / 180.;
        Mat3 z_rotation(cos(z_angle), -sin(z_angle), 0.,
                        sin(z_angle), cos(z_angle), 0.,
                        0., 0., 1.);
        m_right_vector = z_rotation * m_right_vector;
        m_up_vector = z_rotation * m_up_vector;
        m_bottom_left = z_rotation * m_bottom_left;
        m_normal = z_rotation * m_normal;
    }

    RaySquareIntersection intersect(const Ray &ray) const {
        //TODO calculer l'intersection rayon quad
        RaySquareIntersection intersection;
        // 光线与平面平行
        if(Vec3::dot(m_normal, ray.direction()) == 0){
            intersection.intersectionExists = false;
            return intersection;
        }
        // 光线与平面不平行，必有交点
        float t;
        t = Vec3::dot(m_normal, (m_bottom_left - ray.origin())) / Vec3::dot(m_normal, ray.direction());

        // 时间步长为负数，记为没有交点
        if(t < 0){
            intersection.intersectionExists = false;
            return intersection;
        }

        // 计算光线与平面交点
        Vec3 intersect_point = ray.origin() + t * ray.direction();

        // 在正方形块内的局部坐标
        Vec3 local = intersect_point - m_bottom_left;

        float right_length = m_right_vector.length();
        float up_length = m_up_vector.length();

        float u = Vec3::dot(local, m_right_vector) / (right_length * right_length);
        float v = Vec3::dot(local, m_up_vector) / (up_length * up_length);

        // 不在正方形内部，记为没有交点
        if( u < 0 || u > 1 || v < 0 || v > 1){
            intersection.intersectionExists = false;
            return intersection;
        }

        // 在正方向内部，记录交点信息，计算法线
        intersection.intersectionExists = true;
        intersection.t = t;
        intersection.intersection = intersect_point;
        intersection.normal = m_normal;
        intersection.u = u;
        intersection.v = v;
        return intersection;
    }
};
#endif // SQUARE_H
