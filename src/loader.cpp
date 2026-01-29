#include "shader.h"
#include "stb_image.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <stdexcept>
#include <string>
#include <vector>

struct Vertex {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 texCoords;
  glm::vec3 tangent;
};

struct Material {
  unsigned int diffuseTexture;
  float diffuseStrength;
  float specularStrength;
  float shininess;
};

unsigned int loadTexture(const std::string &path) {
  int width, height, channels;
  stbi_set_flip_vertically_on_load(true);

  unsigned char *data = stbi_load(path.c_str(), &width, &height, &channels, 0);

  if (!data)
    throw std::runtime_error("Failed to load texture: " + path);

  GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

  unsigned int textureID;
  glGenTextures(1, &textureID);

  glBindTexture(GL_TEXTURE_2D, textureID);
  glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
               GL_UNSIGNED_BYTE, data);
  glGenerateMipmap(GL_TEXTURE_2D);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  stbi_image_free(data);
  return textureID;
}

class Mesh {
public:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  unsigned int VAO;

  Mesh(const std::vector<Vertex> &vertices,
       const std::vector<unsigned int> &indices)
      : vertices(vertices), indices(indices) {
    setupMesh();
  }

  void Draw() const {
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()),
                   GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
  }

private:
  unsigned int VBO, EBO;

  void setupMesh() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, normal));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, texCoords));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, tangent));

    glBindVertexArray(0);
  }
};

class Model {
public:
  std::vector<Mesh> meshes;
  glm::mat4 modelMatrix{1.0f};
  Material material;

  Model(const std::string &path, const Material &material)
      : material(material) {
    loadModel(path);
  }

  void Draw(Shader &shader) const {
    shader.setMat4("model", modelMatrix);

    shader.setFloat("material.diffuseStrength", material.diffuseStrength);
    shader.setFloat("material.specularStrength", material.specularStrength);
    shader.setFloat("material.shininess", material.shininess);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.diffuseTexture);
    shader.setInt("material.diffuse", 0);

    for (const auto &mesh : meshes)
      mesh.Draw();
  }

private:
  void loadModel(const std::string &path) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        path, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                  aiProcess_FlipUVs | aiProcess_CalcTangentSpace);

    if (!scene || !scene->mRootNode)
      throw std::runtime_error(importer.GetErrorString());

    processNode(scene->mRootNode, scene);
  }

  void processNode(aiNode *node, const aiScene *scene) {
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
      aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
      meshes.push_back(processMesh(mesh));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
      processNode(node->mChildren[i], scene);
  }

  Mesh processMesh(aiMesh *mesh) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
      Vertex v{};

      v.position = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                    mesh->mVertices[i].z};

      v.normal = {mesh->mNormals[i].x, mesh->mNormals[i].y,
                  mesh->mNormals[i].z};

      if (mesh->mTextureCoords[0]) {
        v.texCoords = {mesh->mTextureCoords[0][i].x,
                       mesh->mTextureCoords[0][i].y};
      } else {
        v.texCoords = {0.0f, 0.0f};
      }

      if (mesh->mTangents) {
        v.tangent = {mesh->mTangents[i].x, mesh->mTangents[i].y,
                     mesh->mTangents[i].z};
      }

      vertices.push_back(v);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
      aiFace face = mesh->mFaces[i];
      for (unsigned int j = 0; j < face.mNumIndices; j++)
        indices.push_back(face.mIndices[j]);
    }

    return Mesh(vertices, indices);
  }
};
