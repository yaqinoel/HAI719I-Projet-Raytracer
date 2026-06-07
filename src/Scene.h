#ifndef SCENE_H
#define SCENE_H

#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <omp.h>

#include "Mesh.h"
#include "Sphere.h"
#include "Square.h"


#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif


enum LightType {
    LightType_Point,
    LightType_Spherical,
    LightType_Quad
};


struct Light {
    Vec3 material;
    bool isInCamSpace;
    LightType type;

    Vec3 pos;
    float radius;

    Mesh quad;

    float powerCorrection;

    Light() : powerCorrection(1.0) {}

};

// 随机生成一个单位向量
Vec3 random_unit_vector_marsaglia() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(-1.0, 1.0);

    float x1, x2, s;
    do {
        x1 = dist(gen);
        x2 = dist(gen);
        s = x1 * x1 + x2 * x2;
    } while (s >= 1.0 || s == 0.0);

    float factor = std::sqrt(1.0 - s);
    float x = 2.0 * x1 * factor;
    float y = 2.0 * x2 * factor;
    float z = 1.0 - 2.0 * s;

    return Vec3(x,y,z);
}

Vec3 random_hemisphere_vector(Vec3 N) {
    Vec3 d = random_unit_vector_marsaglia();
    
    if (Vec3::dot(d, N) < 0.0f) {
        d = -1.0f * d;
    }
    return d;
}

Vec3 random_cosine_direction(Vec3 N) {
    static thread_local std::mt19937 generator(std::random_device{}() + omp_get_thread_num());
    std::uniform_real_distribution<float> distribution(0.0, 1.0);
    
    float r1 = distribution(generator);
    float r2 = distribution(generator);

    // 极坐标余弦加权公式
    float z = sqrt(1.0f - r2);
    float phi = 2.0f * M_PI * r1;
    float x = cos(phi) * sqrt(r2);
    float y = sin(phi) * sqrt(r2);
    
    // 需要构建局部坐标系，将其旋转到法线 N 的方向
    
    Vec3 up = (fabs(N[0]) > 0.9f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
    Vec3 tangent = Vec3::cross(up, N);
    tangent.normalize();
    Vec3 bitangent = Vec3::cross(N, tangent);
    
    // 变换到世界坐标
    return x * tangent + y * bitangent + z * N;
}

// 随机在光源上采样
Vec3 randomPointOnLight(Light const &light){
    if(light.type == LightType_Point){
        return light.pos;
    }
    else if(light.type == LightType_Spherical){
        return light.pos + light.radius * random_unit_vector_marsaglia();
    }
    else if(light.type == LightType_Quad){
        return light.pos;
    }

}

struct RaySceneIntersection{
    bool intersectionExists;
    unsigned int typeOfIntersectedObject;
    unsigned int objectIndex;
    float t;
    RayTriangleIntersection rayMeshIntersection;
    RaySphereIntersection raySphereIntersection;
    RaySquareIntersection raySquareIntersection;
    RaySceneIntersection() : intersectionExists(false) , t(FLT_MAX) {}
};



class Scene {
    std::vector< Mesh > meshes;
    std::vector< Sphere > spheres;
    std::vector< Square > squares;
    std::vector< Light > lights;

public:


    Scene() {
    }

    void draw() {
        // iterer sur l'ensemble des objets, et faire leur rendu :
        for( unsigned int It = 0 ; It < meshes.size() ; ++It ) {
            Mesh const & mesh = meshes[It];
            mesh.draw();
        }
        for( unsigned int It = 0 ; It < spheres.size() ; ++It ) {
            Sphere const & sphere = spheres[It];
            sphere.draw();
        }
        for( unsigned int It = 0 ; It < squares.size() ; ++It ) {
            Square const & square = squares[It];
            square.draw();
        }
    }




    RaySceneIntersection computeIntersection(Ray const & ray) {
        RaySceneIntersection result;
        result.t = FLT_MAX;
        result.intersectionExists = false;
        //TODO calculer les intersections avec les objets de la scene et garder la plus proche

        // 检测与球体相交情况
        RaySphereIntersection sphereResult = RaySphereIntersection();
        sphereResult.intersectionExists = false;
        sphereResult.t = FLT_MAX;
        int sphereIndex = 0;

        for( int i=0 ; i < spheres.size(); i++){
            RaySphereIntersection currentResult = spheres[i].intersect(ray);
            // 当前球体存在交点, 且时间步长更小
            if(currentResult.intersectionExists && currentResult.t < sphereResult.t){
                // 更新交点信息并跳出循环
                sphereResult = currentResult;
                sphereIndex = i;
            }
        }
        result.raySphereIntersection = sphereResult;

        // 检测与方块相交情况
        RaySquareIntersection squareResult = RaySquareIntersection();
        squareResult.intersectionExists = false;
        squareResult.t = FLT_MAX;
        int squareIndex = 0;

        for( int i=0 ; i < squares.size(); i++){
            RaySquareIntersection currentResult = squares[i].intersect(ray);
            // 当前方块存在交点, 且时间步长更小
            if(currentResult.intersectionExists && currentResult.t < squareResult.t){
                // 更新交点信息并跳出循环
                squareResult = currentResult;
                squareIndex = i;
            }
        }
        result.raySquareIntersection = squareResult;

        // 检测与面相交情况
        RayTriangleIntersection meshResult = RayTriangleIntersection();
        meshResult.intersectionExists = false;
        meshResult.t = FLT_MAX;
        int meshIndex = 0;

        for( int i=0 ; i < meshes.size(); i++){
            // RayTriangleIntersection currentResult = meshes[i].intersect(ray);
            RayTriangleIntersection currentResult = meshes[i].intersectKDTree(ray);
            // 当前方块存在交点, 且时间步长更小
            if(currentResult.intersectionExists && currentResult.t < meshResult.t){
                // 更新交点信息并跳出循环
                meshResult = currentResult;
                meshIndex = i;
            }
        }
        result.rayMeshIntersection = meshResult;

        // 更新场景交点情况
        
        // 球的交点存在且更小
        if(sphereResult.intersectionExists && sphereResult.t < result.t){
            result.intersectionExists = true;
            result.t = sphereResult.t;
            result.objectIndex = sphereIndex;
            result.typeOfIntersectedObject = 1;    
        }

        // 方块的交点存在且更小
        if(squareResult.intersectionExists && squareResult.t < result.t){
            result.intersectionExists = true;
            result.t = squareResult.t;
            result.objectIndex = squareIndex;
            result.typeOfIntersectedObject = 2;
        }

        // 面的交点存在且更小
        if(meshResult.intersectionExists && meshResult.t < result.t){
            result.intersectionExists = true;
            result.t = meshResult.t;
            result.objectIndex = meshIndex;
            result.typeOfIntersectedObject = 3;
        }
        
        return result;
    }


    Vec3 rayTraceRecursive( Ray ray , int NRemainingBounces ) {
        
        //TODO RaySceneIntersection raySceneIntersection = computeIntersection(ray);
        Vec3 color;

        if(NRemainingBounces <= 0){
            // return Vec3(1, 0, 1);
            return color;
        }
        
        // 物体材质属性
        Vec3 ambient_material;
        Vec3 diffuse_material;
        Vec3 specular_material;
        MaterialType material_type;

        // 环境光 Ia = 环境光系数 * 光源环境光强度
        Vec3 ambient;

        // 漫反射 Id = 漫反射系数 * 光源强度 * 光线与表面法线夹角
        Vec3 diffuse;

        // 镜面反射 R = 镜面反射系数 * 光源强度 * 高光项
        Vec3 specular;
        double shinness;

        Vec3 surface_normal;
        Vec3 light_direction;
        Vec3 intersection;
        Vec3 reflection_direction;
        Vec3 view_direction = -1.f * ray.direction();


        // 计算交点
        RaySceneIntersection raySceneIntersection = computeIntersection(ray);
        
        // 存在交点
        if(raySceneIntersection.intersectionExists){
            float u_coord = 0.0f;
            float v_coord = 0.0f;
            // 判断交点类型

            // 球体交点
            if(raySceneIntersection.typeOfIntersectedObject == 1){
                material_type = spheres[raySceneIntersection.objectIndex].material.type;
                ambient_material = spheres[raySceneIntersection.objectIndex].material.ambient_material;
                diffuse_material = spheres[raySceneIntersection.objectIndex].material.diffuse_material;
                specular_material = spheres[raySceneIntersection.objectIndex].material.specular_material;
                shinness = spheres[raySceneIntersection.objectIndex].material.shininess;
                surface_normal = raySceneIntersection.raySphereIntersection.normal;
                intersection = raySceneIntersection.raySphereIntersection.intersection;
            }

            // 方块交点
            if(raySceneIntersection.typeOfIntersectedObject == 2){
                material_type = squares[raySceneIntersection.objectIndex].material.type;
                ambient_material = squares[raySceneIntersection.objectIndex].material.ambient_material;
                if(squares[raySceneIntersection.objectIndex].material.hasTexture){
                    u_coord = raySceneIntersection.raySquareIntersection.u;
                    v_coord = raySceneIntersection.raySquareIntersection.v;
                    diffuse_material = squares[raySceneIntersection.objectIndex].material.getTextureColor(u_coord, v_coord);
                }
                else 
                    diffuse_material = squares[raySceneIntersection.objectIndex].material.diffuse_material;
                specular_material = squares[raySceneIntersection.objectIndex].material.specular_material;
                shinness = squares[raySceneIntersection.objectIndex].material.shininess;
                surface_normal = raySceneIntersection.raySquareIntersection.normal;
                intersection = raySceneIntersection.raySquareIntersection.intersection;
            }

            // 面交点
            if(raySceneIntersection.typeOfIntersectedObject == 3){
                material_type = meshes[raySceneIntersection.objectIndex].material.type;
                ambient_material = meshes[raySceneIntersection.objectIndex].material.ambient_material;
                diffuse_material = meshes[raySceneIntersection.objectIndex].material.diffuse_material;
                specular_material = meshes[raySceneIntersection.objectIndex].material.specular_material;
                shinness = meshes[raySceneIntersection.objectIndex].material.shininess;
                surface_normal = raySceneIntersection.rayMeshIntersection.normal;
                intersection = raySceneIntersection.rayMeshIntersection.intersection;
            }

            // 观察到物体的内部,直接返回
            if(Vec3::dot(view_direction,surface_normal) <= 0.f && material_type != Material_Glass)
                return color; 

            // 镜面反射物体
            if(material_type == Material_Mirror){
                Vec3 ray_direction = -1.0f * ray.direction();
                Vec3 reflect_direction = 2 * Vec3::dot(surface_normal, ray_direction) * surface_normal - ray_direction;
                reflect_direction.normalize();
                Ray reflect_ray = Ray(intersection + 0.0001 * reflect_direction, reflect_direction);
                // return color = rayTraceRecursive(reflect_ray, 1);
                return color = rayTraceRecursive(reflect_ray, NRemainingBounces - 1);
            }

            // 透明物体   
            if(material_type == Material_Glass){
                float index_medium = spheres[raySceneIntersection.objectIndex].material.index_medium;
                Vec3 ray_direction = ray.direction();
                Vec3 normale = surface_normal;
                
                float n1 = 1.0f;           // 空气折射率
                float n2 = index_medium;   // 玻璃折射率
                float eta;
                float cos_theta_i = -Vec3::dot(normale, ray_direction);

                // 从空气进入球内
                if(cos_theta_i > 0){
                    eta = n1 / n2;
                } 
                // 从球内进入空气
                else {
                    eta = n2 / n1;
                    normale = -1.0f * surface_normal;
                    cos_theta_i = -cos_theta_i;
                }

                // 计算全内反射判别式 k
                float k = 1.0f - eta * eta * (1.0f - cos_theta_i * cos_theta_i);

                // 计算菲涅尔反射系数 R 
                float R = 1.0f;
                
                // Schlick近似
                if (k >= 0.0f) {
                    // R0 是垂直入射时的反射率
                    float r0 = (n1 - n2) / (n1 + n2);
                    r0 = r0 * r0;
                    
                    // R(theta) = R0 + (1-R0) * (1 - cos(theta))^5
                    float one_minus_cos = 1.0f - cos_theta_i;
                    R = r0 + (1.0f - r0) * pow(one_minus_cos, 5);
                }

                // 蒙特卡洛采样：根据 R 的概率决定是反射还是折射
                static thread_local std::mt19937 generator(std::random_device{}() + omp_get_thread_num());
                std::uniform_real_distribution<float> distribution(0.0, 1.0);
                float random_val = distribution(generator);

                // 反射/全内反射
                if (random_val < R) {
                    Vec3 reflect_dir = ray_direction + 2.0f * cos_theta_i * normale;
                    reflect_dir.normalize();
                    Ray reflect_ray(intersection + 0.001f * reflect_dir, reflect_dir);
                    return color = rayTraceRecursive(reflect_ray, NRemainingBounces - 1);
                } 
                // 折射
                else {
                    Vec3 refraction_dir = eta * ray_direction + (eta * cos_theta_i - sqrtf(k)) * normale;
                    refraction_dir.normalize();
                    Ray refractionRay(intersection + 0.001f * refraction_dir, refraction_dir);
                    
                    // return color = diffuse_material * rayTraceRecursive(refractionRay, NRemainingBounces - 1);
                    return color = rayTraceRecursive(refractionRay, NRemainingBounces - 1);
                }
            }

            // 环境光
            ambient = ambient_material;
            color += ambient;

            // 根据光源计算颜色
            for (int i = 0; i < lights.size(); i++)
            {

                // 计算阴影
                int numShadowSamples = (lights[i].type == LightType_Point ? 1 : 8);  //  阴影采样次数
                int unoccluded = 0; // 未被遮挡的次数
                float glass_unoccluded = 0.f;
                float visibility = 1.0f;
                Vec3 lightSample;   // 光源上采样点
                Vec3 toLight;

                // 从光源位置样
                for(int j = 0; j < numShadowSamples; j++){
                    lightSample = randomPointOnLight(lights[i]);

                    // 计算阴影
                    toLight = lightSample - intersection;
                    toLight.normalize();
                    float distanceToLight = (lightSample - intersection).length();

                    // 阴影检测射线
                    Ray shadowRay(intersection + toLight * 0.001, toLight);

                    RaySceneIntersection shadowIntersection = computeIntersection(shadowRay);
                    if(shadowIntersection.intersectionExists){
                        Vec3 hitPoint;
                        float distanceToHitPoint;
                        // 与球有交点
                        if(shadowIntersection.typeOfIntersectedObject == 1){
                            hitPoint = shadowIntersection.raySphereIntersection.intersection;
                            // 玻璃球
                            if(spheres[shadowIntersection.objectIndex].material.type == Material_Glass){
                                glass_unoccluded++;
                                continue;
                            }
                        }
                        // 与正方形有交点
                        else if(shadowIntersection.typeOfIntersectedObject == 2){
                            hitPoint = shadowIntersection.raySquareIntersection.intersection;
                        }
                        // 与面有交点
                        else if(shadowIntersection.typeOfIntersectedObject == 3){
                            hitPoint = shadowIntersection.rayMeshIntersection.intersection;
                        }
                        distanceToHitPoint = (hitPoint - intersection).length(); 
                        // 如果距离差大于一定阈值，则判断不在阴影中，可见性加1
                        if(distanceToHitPoint > distanceToLight - 0.0001){
                            unoccluded++;                
                        }
                    }else unoccluded++;
                }   
                visibility = ((float)unoccluded + glass_unoccluded * 0.4) / numShadowSamples ; 
                // visibility = ((float)unoccluded) / numShadowSamples ; 
                // 结束计算阴影

                // 计算颜色
                light_direction = lights[i].pos - intersection;
                light_direction.normalize();
                // 漫反射
                diffuse = diffuse_material * lights[i].material * lights[i].powerCorrection * std::max(0.f, Vec3::dot(surface_normal,light_direction));
                
                // 反射高光
                reflection_direction = 2 * Vec3::dot(surface_normal, light_direction) * surface_normal - light_direction; 
                reflection_direction.normalize();
                float specFactor = std::pow(std::max(0.0f, Vec3::dot(reflection_direction, view_direction)),shinness);
                specular = specular_material * lights[i].material * lights[i].powerCorrection * specFactor;

                color += (diffuse + specular) * visibility;
 
            } // 结束光源循环

            // 发射次级光线累计颜色
            Vec3 seconde_ray_dir = random_hemisphere_vector(surface_normal);
            Ray seconde_ray = Ray(intersection + 0.0001 * seconde_ray_dir, seconde_ray_dir );
            color += diffuse_material *  rayTraceRecursive(seconde_ray, NRemainingBounces - 1) * 0.6 * Vec3::dot(seconde_ray_dir,surface_normal);
        } // 结束存在交点

        return color;
    }


    Vec3 rayTrace( Ray const & rayStart ) {
        //TODO appeler la fonction recursive
        Vec3 color;
        color = rayTraceRecursive(rayStart, 5);
        return color;
    }

    void setup_single_sphere() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            // light.type = LightType_Point;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(0. , 0. , 0.);
            s.m_radius = 1.f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,0.,0.);
            s.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s.material.shininess = 20;
        }


    }

    void setup_single_square() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0, 0.0, 0.0 );
            s.material.specular_material = Vec3( 0.8,0.8,0.8 );
            s.material.shininess = 20;    
        }
    }

    void setup_cornell_box(){
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3( 0.0, 1.5, 0.0 );
            light.radius = 0.5f;
            light.powerCorrection = 1.0f;
            // light.type = LightType_Point;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        { //Back Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Left Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,0.,0. );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.0,1.0,0.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        // { //Front Wall
        //     squares.resize( squares.size() + 1 );
        //     Square & s = squares[squares.size() - 1];
        //     s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
        //     s.translate(Vec3(0., 0., -2.));
        //     s.scale(Vec3(2., 2., 1.));
        //     s.rotate_y(180);
        //     s.build_arrays();
        //     s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
        //     s.material.ambient_material = 0.1 * s.material.diffuse_material;
        //     s.material.specular_material = Vec3( 1.0,1.0,1.0 );
        //     s.material.shininess = 16;
        // }


        { //GLASS Sphere

            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0, -1.25, 0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Glass;
            s.material.diffuse_material = Vec3( 1.,0.,0. );
            s.material.ambient_material = 0.05 * s.material.diffuse_material;
            s.material.specular_material = Vec3( 1.,0.,0. );
            s.material.shininess = 16;
            s.material.transparency = 0.5;
            s.material.index_medium = 1.4;
        }


        { //MIRRORED Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, -1.25, -0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.ambient_material = 0.05 * s.material.diffuse_material;
            s.material.specular_material = Vec3(  1.,1.,1. );
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }

    }

    void setup_maillage() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

         {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3( 0., 1.5, 1 );
            light.radius = 0.4f;
            light.powerCorrection = 0.9f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            meshes.resize( meshes.size() + 1 );
            Mesh & m = meshes[meshes.size() - 1];
            m.loadOFF("./data/suzanne.off");
            m.scale(Vec3(0.7,0.7,0.7));
            m.translate(Vec3(0., 0., -0.5));
            m.build_arrays();
            m.material.type = Material_Diffuse_Blinn_Phong;
            m.material.diffuse_material = Vec3( 1.,0.7,0.4);
            m.material.ambient_material = 0.1 * m.material.diffuse_material;
            m.material.specular_material = Vec3( 0.2,0.2,0.2 );
            m.material.shininess = 20;
        }

        { //Back Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.build_arrays();
            s.material.loadTexture("./img/sphereTextures/s7.ppm");
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Left Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,0.,0. );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.0,1.0,0.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,1.0 );
            s.material.ambient_material = 0.1 * s.material.diffuse_material;
            s.material.specular_material = 0.1 * s.material.diffuse_material;
            s.material.shininess = 128;
        }

        { //Glass Sphere

            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0, -1.25, 0.8);
            s.m_radius = 0.8f;
            s.build_arrays();
            s.material.type = Material_Glass;
            s.material.diffuse_material = Vec3( 1.,0.,0. );
            s.material.ambient_material = 0.05 * s.material.diffuse_material;
            s.material.specular_material = Vec3( 1.,0.,0. );
            s.material.shininess = 16;
            s.material.transparency = 1.0;
            s.material.index_medium = 1.4;
        }


        { //Mirror Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, -1.25, -0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.ambient_material = 0.05 * s.material.diffuse_material;
            s.material.specular_material = Vec3(  1.,1.,1. );
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }
    }
};



#endif
