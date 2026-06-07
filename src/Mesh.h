#ifndef MESH_H
#define MESH_H


#include <vector>
#include <string>
#include "Vec3.h"
#include "Ray.h"
#include "Triangle.h"
#include "Material.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cfloat>

// -------------------------------------------
// KD-Tree class
// -------------------------------------------


// AABB包围盒
struct AABB {
    Vec3 min, max;

    AABB() : min(Vec3(FLT_MAX, FLT_MAX, FLT_MAX)), max(Vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX)) {}

    // 扩展包围盒以包含一个点
    void extend(const Vec3& p) {
        min[0] = std::min(min[0], p[0]);
        min[1] = std::min(min[1], p[1]);
        min[2] = std::min(min[2], p[2]);
        max[0] = std::max(max[0], p[0]);
        max[1] = std::max(max[1], p[1]);
        max[2] = std::max(max[2], p[2]);
    }

    // 扩展包围盒以包含另一个包围盒
    void extend(const AABB& other) {
        min[0] = std::min(min[0], other.min[0]);
        min[1] = std::min(min[1], other.min[1]);
        min[2] = std::min(min[2], other.min[2]);
        max[0] = std::max(max[0], other.max[0]);
        max[1] = std::max(max[1], other.max[1]);
        max[2] = std::max(max[2], other.max[2]);
    }

    // 为所有维度添加小的padding,避免边界情况
    void pad() {
        float epsilon = 1e-4f;
        for (int i = 0; i < 3; ++i) {
            float extent = max[i] - min[i];
            if (extent < epsilon) {
                min[i] -= epsilon;
                max[i] += epsilon;
            } else {
                min[i] -= epsilon * 0.01f;
                max[i] += epsilon * 0.01f;
            }
        }
    }

    // AABB 与光线的相交检测
    bool intersect(const Ray& ray, float& tMinOut, float& tMaxOut) const {
        // 初始化 tmin 和 tmax 为整个光线范围
        float tmin = 0.0001f;
        float tmax = FLT_MAX;

        Vec3 pos = ray.origin();
        Vec3 dir = ray.direction();

        for (int i = 0; i < 3; ++i) {
            // 处理光线平行于平面的情况
            if (std::abs(dir[i]) < 1e-6f) {
                // 如果光线平行且原点不在 slab 范围内，则无交点
                if (pos[i] < min[i] || pos[i] > max[i]) {
                    return false;
                }
                continue; 
            }

            float invD = 1.0f / dir[i];
            float t0 = (min[i] - pos[i]) * invD;
            float t1 = (max[i] - pos[i]) * invD;

            if (invD < 0.0f) std::swap(t0, t1);

            tmin = std::max(tmin, t0);
            tmax = std::min(tmax, t1);

            // 如果区间失效（进入时间晚于离开时间），则无交点
            if (tmax < tmin) return false;
        }

        tMinOut = tmin;
        tMaxOut = tmax;

        // 确保交点在光线前方
        return tmax >= tmin;
    }
    
    // 获取最长轴 (0=x, 1=y, 2=z)
    int getLongestAxis() const {
        Vec3 extent = max - min;
        if (extent[0] > extent[1] && extent[0] > extent[2]) return 0;
        if (extent[1] > extent[2]) return 1;
        return 2;
    }
};

// KD-Tree 节点
struct KdNode {
    AABB bbox;
    KdNode *left = nullptr;
    KdNode *right = nullptr;
    std::vector<int> triangleIndices; // 仅叶子节点存储三角形索引
    bool isLeaf = false;

    ~KdNode() {
        if (left) delete left;
        if (right) delete right;
    }
};


// -------------------------------------------
// Basic Mesh class
// -------------------------------------------

struct MeshVertex {
    inline MeshVertex () {}
    inline MeshVertex (const Vec3 & _p, const Vec3 & _n) : position (_p), normal (_n) , u(0) , v(0) {}
    inline MeshVertex (const MeshVertex & vertex) : position (vertex.position), normal (vertex.normal) , u(vertex.u) , v(vertex.v) {}
    inline virtual ~MeshVertex () {}
    inline MeshVertex & operator = (const MeshVertex & vertex) {
        position = vertex.position;
        normal = vertex.normal;
        u = vertex.u;
        v = vertex.v;
        return (*this);
    }
    // membres :
    Vec3 position; // une position
    Vec3 normal; // une normale
    float u,v; // coordonnees uv
};

struct MeshTriangle {
    inline MeshTriangle () {
        v[0] = v[1] = v[2] = 0;
    }
    inline MeshTriangle (const MeshTriangle & t) {
        v[0] = t.v[0];   v[1] = t.v[1];   v[2] = t.v[2];
    }
    inline MeshTriangle (unsigned int v0, unsigned int v1, unsigned int v2) {
        v[0] = v0;   v[1] = v1;   v[2] = v2;
    }
    unsigned int & operator [] (unsigned int iv) { return v[iv]; }
    unsigned int operator [] (unsigned int iv) const { return v[iv]; }
    inline virtual ~MeshTriangle () {}
    inline MeshTriangle & operator = (const MeshTriangle & t) {
        v[0] = t.v[0];   v[1] = t.v[1];   v[2] = t.v[2];
        return (*this);
    }
    // membres :
    unsigned int v[3];
};




class Mesh {
protected:
    void build_positions_array() {
        positions_array.resize( 3 * vertices.size() );
        for( unsigned int v = 0 ; v < vertices.size() ; ++v ) {
            positions_array[3*v + 0] = vertices[v].position[0];
            positions_array[3*v + 1] = vertices[v].position[1];
            positions_array[3*v + 2] = vertices[v].position[2];
        }
    }
    void build_normals_array() {
        normalsArray.resize( 3 * vertices.size() );
        for( unsigned int v = 0 ; v < vertices.size() ; ++v ) {
            normalsArray[3*v + 0] = vertices[v].normal[0];
            normalsArray[3*v + 1] = vertices[v].normal[1];
            normalsArray[3*v + 2] = vertices[v].normal[2];
        }
    }
    void build_UVs_array() {
        uvs_array.resize( 2 * vertices.size() );
        for( unsigned int vert = 0 ; vert < vertices.size() ; ++vert ) {
            uvs_array[2*vert + 0] = vertices[vert].u;
            uvs_array[2*vert + 1] = vertices[vert].v;
        }
    }
    void build_triangles_array() {
        triangles_array.resize( 3 * triangles.size() );
        for( unsigned int t = 0 ; t < triangles.size() ; ++t ) {
            triangles_array[3*t + 0] = triangles[t].v[0];
            triangles_array[3*t + 1] = triangles[t].v[1];
            triangles_array[3*t + 2] = triangles[t].v[2];
        }
    }
public:
    std::vector<MeshVertex> vertices;
    std::vector<MeshTriangle> triangles;

    std::vector< float > positions_array;
    std::vector< float > normalsArray;
    std::vector< float > uvs_array;
    std::vector< unsigned int > triangles_array;

    KdNode* root = nullptr; // KD-Tree 的根节点

    Material material;

    void loadOFF (const std::string & filename);
    void recomputeNormals ();
    void centerAndScaleToUnit ();
    void scaleUnit ();


    virtual
    void build_arrays() {
        recomputeNormals();
        build_positions_array();
        build_normals_array();
        build_UVs_array();
        build_triangles_array();
        buildKdTree();
    }


    void translate( Vec3 const & translation ){
        for( unsigned int v = 0 ; v < vertices.size() ; ++v ) {
            vertices[v].position += translation;
        }
        recomputeNormals();
        build_positions_array();
        build_normals_array();
        // buildKdTree();
    }

    void apply_transformation_matrix( Mat3 transform ){
        for( unsigned int v = 0 ; v < vertices.size() ; ++v ) {
            vertices[v].position = transform*vertices[v].position;
        }
               recomputeNormals();
               build_positions_array();
               build_normals_array();
            //    buildKdTree();
    }

    void scale( Vec3 const & scale ){
        Mat3 scale_matrix(scale[0], 0., 0.,
                          0., scale[1], 0.,
                          0., 0., scale[2]); //Matrice de transformation de mise à l'échelle
        apply_transformation_matrix( scale_matrix );
    }

    void rotate_x ( float angle ){
        float x_angle = angle * M_PI / 180.;
        Mat3 x_rotation(1., 0., 0.,
                        0., cos(x_angle), -sin(x_angle),
                        0., sin(x_angle), cos(x_angle));
        apply_transformation_matrix( x_rotation );
    }

    void rotate_y ( float angle ){
        float y_angle = angle * M_PI / 180.;
        Mat3 y_rotation(cos(y_angle), 0., sin(y_angle),
                        0., 1., 0.,
                        -sin(y_angle), 0., cos(y_angle));
        apply_transformation_matrix( y_rotation );
    }

    void rotate_z ( float angle ){
        float z_angle = angle * M_PI / 180.;
        Mat3 z_rotation(cos(z_angle), -sin(z_angle), 0.,
                        sin(z_angle), cos(z_angle), 0.,
                        0., 0., 1.);
        apply_transformation_matrix( z_rotation );
    }


    void draw() const {
        if( triangles_array.size() == 0 ) return;
        GLfloat material_color[4] = {material.diffuse_material[0],
                                     material.diffuse_material[1],
                                     material.diffuse_material[2],
                                     1.0};

        GLfloat material_specular[4] = {material.specular_material[0],
                                        material.specular_material[1],
                                        material.specular_material[2],
                                        1.0};

        GLfloat material_ambient[4] = {material.ambient_material[0],
                                       material.ambient_material[1],
                                       material.ambient_material[2],
                                       1.0};

        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, material_specular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, material_color);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, material_ambient);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, material.shininess);

        glEnableClientState(GL_VERTEX_ARRAY) ;
        glEnableClientState (GL_NORMAL_ARRAY);
        glNormalPointer (GL_FLOAT, 3*sizeof (float), (GLvoid*)(normalsArray.data()));
        glVertexPointer (3, GL_FLOAT, 3*sizeof (float) , (GLvoid*)(positions_array.data()));
        glDrawElements(GL_TRIANGLES, triangles_array.size(), GL_UNSIGNED_INT, (GLvoid*)(triangles_array.data()));

    }

    // 光线与Mesh相交
    RayTriangleIntersection intersect( Ray const & ray ) const {
        RayTriangleIntersection closestIntersection;
        closestIntersection.t = FLT_MAX;
        // Note :
        // Creer un objet Triangle pour chaque face
        // Vous constaterez des problemes de précision
        // solution : ajouter un facteur d'échelle lors de la création du Triangle : float triangleScaling = 1.000001;
        closestIntersection.intersectionExists = false;
        float triangleScaling = 1.000001f;

        int hit_triangle_index = -1;
        Vec3 p0,p1,p2;
        Triangle currentTriangle(p0, p1, p2);

        for(size_t i = 0; i < triangles.size(); i++) {
            unsigned int v0_idx = triangles[i][0];
            unsigned int v1_idx = triangles[i][1];
            unsigned int v2_idx = triangles[i][2];

            // position
            p0 = vertices[v0_idx].position;
            p1 = vertices[v1_idx].position;
            p2 = vertices[v2_idx].position;


            Vec3 center = (p0 + p1 + p2) / 3.0f;
            p0 = center + (p0 - center) * triangleScaling;
            p1 = center + (p1 - center) * triangleScaling;
            p2 = center + (p2 - center) * triangleScaling;

            
            RayTriangleIntersection result = currentTriangle.getIntersection(ray);

            if(result.intersectionExists && result.t < closestIntersection.t) {
                closestIntersection = result;
                hit_triangle_index = i;
            }
        }

        // 插值
        if(closestIntersection.intersectionExists) {
            unsigned int v0_idx = triangles[hit_triangle_index][0];
            unsigned int v1_idx = triangles[hit_triangle_index][1];
            unsigned int v2_idx = triangles[hit_triangle_index][2];
            // normal
            Vec3 n0 = vertices[v0_idx].normal;
            Vec3 n1 = vertices[v1_idx].normal;
            Vec3 n2 = vertices[v2_idx].normal;

            // uv
            float u0 = vertices[v0_idx].u;
            float u1 = vertices[v1_idx].u;
            float u2 = vertices[v2_idx].u;
            float v0 = vertices[v0_idx].v;
            float v1 = vertices[v1_idx].v;
            float v2 = vertices[v2_idx].v;

            // weight
            float w0 = closestIntersection.w0;
            float w1 = closestIntersection.w1;
            float w2 = closestIntersection.w2;

            closestIntersection.normal = n0 * w0 + n1 * w1 + n2 * w2;
            closestIntersection.u = u0 * w0 + u1 * w1 + u2 * w2;
            closestIntersection.v = v0 * w0 + v1 * w1 + v2 * w2;
        }

        return closestIntersection;
    }

    // 光线与Mesh相交- KDTree版
    RayTriangleIntersection intersectKDTree( Ray const & ray ) const {
        RayTriangleIntersection closestIntersection;
        closestIntersection.t = FLT_MAX;
        closestIntersection.intersectionExists = false;

        int hit_triangle_index = -1;

        // 判断能否使用KDTree
        if (root) {
            intersectKdTreeRecursive(root, ray, closestIntersection, hit_triangle_index);
        } else {
            return intersect(ray);
        }

        // 对顶点属性进行插值
        if(closestIntersection.intersectionExists && hit_triangle_index != -1) {
            unsigned int v0_idx = triangles[hit_triangle_index][0];
            unsigned int v1_idx = triangles[hit_triangle_index][1];
            unsigned int v2_idx = triangles[hit_triangle_index][2];
            
            // normal
            Vec3 n0 = vertices[v0_idx].normal;
            Vec3 n1 = vertices[v1_idx].normal;
            Vec3 n2 = vertices[v2_idx].normal;

            // uv
            float u0 = vertices[v0_idx].u;
            float u1 = vertices[v1_idx].u;
            float u2 = vertices[v2_idx].u;
            float v0 = vertices[v0_idx].v;
            float v1 = vertices[v1_idx].v;
            float v2 = vertices[v2_idx].v;

            // weight
            float w0 = closestIntersection.w0;
            float w1 = closestIntersection.w1;
            float w2 = closestIntersection.w2;

            closestIntersection.normal = n0 * w0 + n1 * w1 + n2 * w2;
            closestIntersection.u = u0 * w0 + u1 * w1 + u2 * w2;
            closestIntersection.v = v0 * w0 + v1 * w1 + v2 * w2;
            
            // 重新归一化插值后的法线
            closestIntersection.normal.normalize();
        }

        return closestIntersection;
    }

    // 计算某个三角形的包围盒
    AABB getTriangleBoundingBox(int triangleIndex) {
        AABB box;
        box.extend(vertices[triangles[triangleIndex][0]].position);
        box.extend(vertices[triangles[triangleIndex][1]].position);
        box.extend(vertices[triangles[triangleIndex][2]].position);
        return box;
    }

    // 获取三角形重心
    Vec3 getTriangleCentroid(int triangleIndex) {
        Vec3 p0 = vertices[triangles[triangleIndex][0]].position;
        Vec3 p1 = vertices[triangles[triangleIndex][1]].position;
        Vec3 p2 = vertices[triangles[triangleIndex][2]].position;
        return (p0 + p1 + p2) / 3.0f;
    }

    // 递归构建函数
    KdNode* buildKdTreeRecursive(std::vector<int>& indices, int depth) {
        KdNode* node = new KdNode();
        
        // 计算当前节点的包围盒
        for (int idx : indices) {
            node->bbox.extend(getTriangleBoundingBox(idx));
        }

        node->bbox.pad();

        // 终止条件：三角形数量少于 10 或者深度太深
        if (indices.size() < 10 || depth > 20) {
            node->isLeaf = true;
            node->triangleIndices = indices;
            return node;
        }

        // 选择分裂轴
        int axis = node->bbox.getLongestAxis();

        // 根据重心在分裂轴上的位置排序
        std::sort(indices.begin(), indices.end(), [&](int a, int b) {
            return getTriangleCentroid(a)[axis] < getTriangleCentroid(b)[axis];
        });

        // 分裂
        int mid = indices.size() / 2;
        std::vector<int> leftIndices(indices.begin(), indices.begin() + mid);
        std::vector<int> rightIndices(indices.begin() + mid, indices.end());

        if (leftIndices.empty() || rightIndices.empty()) {
            node->isLeaf = true;
            node->triangleIndices = indices;
            return node;
        }
        // 递归创建子节点
        node->left = buildKdTreeRecursive(leftIndices, depth + 1);
        node->right = buildKdTreeRecursive(rightIndices, depth + 1);

        return node;
    }

    // 构建 KD-Tree
    void buildKdTree() {
        if (root) delete root;
        std::vector<int> indices(triangles.size());
        for (size_t i = 0; i < triangles.size(); ++i) indices[i] = i;
        root = buildKdTreeRecursive(indices, 0);
        std::cout << "KD-Tree built with " << triangles.size() << " triangles." << std::endl;
    }

    // 在 buildKdTree 后添加
    void validateKdTree() {
        int totalLeafTriangles = 0;
        std::function<void(KdNode*)> count = [&](KdNode* node) {
            if (!node) return;
            if (node->isLeaf) {
                totalLeafTriangles += node->triangleIndices.size();
            } else {
                count(node->left);
                count(node->right);
            }
        };
        count(root);
        std::cout << "Total triangles in leaves: " << totalLeafTriangles << std::endl;
        std::cout << "Original triangles: " << triangles.size() << std::endl;
    }

    // 递归遍历查找最近交点
    void intersectKdTreeRecursive(KdNode* node, const Ray& ray, RayTriangleIntersection& closestIntersection, int& hit_triangle_index) const {
        // 检查光线是否与当前节点包围盒相交
        float tMinBox, tMaxBox;
        if (!node || !node->bbox.intersect(ray, tMinBox, tMaxBox)) {
            return; 
        }
        
        // 如果包围盒相交，但距离比当前找到的最近交点还要远，则不必进入
        if (tMinBox > closestIntersection.t) {
            return;
        }

        // 如果是叶子节点，遍历其中所有三角形
        if (node->isLeaf) {
            for (int idx : node->triangleIndices) {
                Vec3 p0 = vertices[triangles[idx][0]].position;
                Vec3 p1 = vertices[triangles[idx][1]].position;
                Vec3 p2 = vertices[triangles[idx][2]].position;

                Vec3 center = (p0 + p1 + p2) / 3.0f;
                p0 = center + (p0 - center);
                p1 = center + (p1 - center);
                p2 = center + (p2 - center);

                Triangle currentTriangle(p0, p1, p2);
                RayTriangleIntersection result = currentTriangle.getIntersection(ray);

                if (result.intersectionExists && result.t < closestIntersection.t) {
                    closestIntersection = result;
                    hit_triangle_index = idx;
                }
            }
            return;
        }

        // 如果是内部节点，递归遍历子节点
        if(node->left) intersectKdTreeRecursive(node->left, ray, closestIntersection, hit_triangle_index);
        if(node->right) intersectKdTreeRecursive(node->right, ray, closestIntersection, hit_triangle_index);
    }
};




#endif
