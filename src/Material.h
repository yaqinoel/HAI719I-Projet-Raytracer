#ifndef MATERIAL_H
#define MATERIAL_H

#include "imageLoader.h"
#include "Vec3.h"
#include <cmath>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif


enum MaterialType {
    Material_Diffuse_Blinn_Phong ,
    Material_Glass,
    Material_Mirror
};


struct Material {
    Vec3 ambient_material;
    Vec3 diffuse_material;
    Vec3 specular_material;
    double shininess;

    float index_medium;
    float transparency;

    MaterialType type;

    // 纹理图片
    ppmLoader::ImageRGB textureImage;
    bool hasTexture = false;

    Material() {
        type = Material_Diffuse_Blinn_Phong;
        transparency = 0.0;
        index_medium = 1.0;
        ambient_material = Vec3(0., 0., 0.);
    }

    void loadTexture(const std::string& filename) {
        ppmLoader::load_ppm(textureImage, filename);
        if (textureImage.w > 0 && textureImage.h > 0) {
            hasTexture = true;
            std::cout << "Texture loaded: " << filename << " (" << textureImage.w << "x" << textureImage.h << ")" << std::endl;
        } else {
            hasTexture = false;
            std::cerr << "Failed to load texture: " << filename << std::endl;
        }
    }

    Vec3 getTextureColor(float u, float v) const {
        if (!hasTexture) {
            return diffuse_material; // 如果没有纹理，返回默认颜色
        }

        // 处理 UV 重复
        u = u - floor(u);
        v = v - floor(v);

        // 将 UV 映射到像素坐标
        int x = static_cast<int>(u * (textureImage.w - 1));
        int y = static_cast<int>((1.0f - v) * (textureImage.h - 1)); 

        // 边界安全检查
        x = std::max(0, std::min(x, textureImage.w - 1));
        y = std::max(0, std::min(y, textureImage.h - 1));

        // 计算索引并取色
        int index = y * textureImage.w + x;
        const ppmLoader::RGB& pixel = textureImage.data[index];

        // 归一化
        return Vec3(pixel.r / 255.0f, pixel.g / 255.0f, pixel.b / 255.0f);
    }
};



#endif // MATERIAL_H
