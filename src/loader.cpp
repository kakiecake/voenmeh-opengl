#include "shader.h"
#include "stb_image.h"
#include "tiny_obj_loader.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>

struct Vertex {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 texCoords;
  glm::vec3 tangent;
};

struct Texture {
  unsigned int id;  // OpenGL texture ID
  std::string type; // "texture_diffuse", "texture_normal", etc.
  std::string path; // For caching / debugging
};

unsigned loadTexture(const std::string &path) {
  int w, h, c;
  stbi_set_flip_vertically_on_load(true);
  unsigned char *data = stbi_load(path.c_str(), &w, &h, &c, 0);

  if (!data)
    throw std::runtime_error("Texture load failed");

  GLenum format = (c == 4) ? GL_RGBA : GL_RGB;

  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE,
               data);
  glGenerateMipmap(GL_TEXTURE_2D);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  stbi_image_free(data);
  return tex;
}

class Mesh {
public:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;

  unsigned int VAO;

  Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
       std::vector<Texture> textures)
      : vertices(vertices), indices(indices), textures(textures) {
    setupMesh();
  }

  void Draw(Shader &shader) {
    unsigned int diffuseNr = 1;
    unsigned int specularNr = 1;
    unsigned int normalNr = 1;

    for (unsigned int i = 0; i < textures.size(); i++) {
      glActiveTexture(GL_TEXTURE0 + i);

      std::string number;
      std::string name = textures[i].type;

      if (name == "texture_diffuse")
        number = std::to_string(diffuseNr++);
      else if (name == "texture_specular")
        number = std::to_string(specularNr++);
      else if (name == "texture_normal")
        number = std::to_string(normalNr++);

      shader.setInt(name + number, i);
      glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()),
                   GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glActiveTexture(GL_TEXTURE0);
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

    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);

    // Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, normal));

    // TexCoords
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, texCoords));

    // Tangent
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, tangent));

    glBindVertexArray(0);
  }
};

class Model {
public:
  std::vector<Mesh> meshes;
  std::string directory;
  std::vector<Texture> texturesLoaded; // prevents duplicates
  glm::mat4 modelVec = glm::mat4(1.0f);

  Model(const std::string &path) { loadModel(path); }

  void Draw(Shader &shader) {
    shader.setMat4("model", modelVec);
    for (auto &mesh : meshes)
      mesh.Draw(shader);
  }

private:
  void loadModel(const std::string &path) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        path, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                  aiProcess_FlipUVs | aiProcess_CalcTangentSpace);

    if (!scene || !scene->mRootNode)
      throw std::runtime_error(importer.GetErrorString());

    directory = path.substr(0, path.find_last_of('/'));
    processNode(scene->mRootNode, scene);
  }

  void processNode(aiNode *node, const aiScene *scene) {
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
      aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
      meshes.push_back(processMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
      processNode(node->mChildren[i], scene);
  }

  Mesh processMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
      Vertex vertex;

      vertex.position = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                         mesh->mVertices[i].z};

      vertex.normal = {mesh->mNormals[i].x, mesh->mNormals[i].y,
                       mesh->mNormals[i].z};

      if (mesh->mTextureCoords[0]) {
        vertex.texCoords = {mesh->mTextureCoords[0][i].x,
                            mesh->mTextureCoords[0][i].y};
      } else
        vertex.texCoords = {0.0f, 0.0f};

      vertex.tangent = mesh->mTangents ? glm::vec3(mesh->mTangents[i].x,
                                                   mesh->mTangents[i].y,
                                                   mesh->mTangents[i].z)
                                       : glm::vec3(0.0f);

      vertices.push_back(vertex);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
      aiFace face = mesh->mFaces[i];
      for (unsigned int j = 0; j < face.mNumIndices; j++)
        indices.push_back(face.mIndices[j]);
    }

    aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

    auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE,
                                            "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

    auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR,
                                             "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

    auto normalMaps =
        loadMaterialTextures(material, aiTextureType_NORMALS, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

    return Mesh(vertices, indices, textures);
  }

  std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type,
                                            const std::string &typeName) {
    std::vector<Texture> textures;

    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
      aiString str;
      mat->GetTexture(type, i, &str);

      std::string filename = directory + "/" + str.C_Str();

      // texture cache check
      bool skip = false;
      for (auto &loaded : texturesLoaded) {
        if (loaded.path == filename) {
          textures.push_back(loaded);
          skip = true;
          break;
        }
      }

      if (!skip) {
        Texture texture;
        texture.id = loadTexture(filename);
        texture.type = typeName;
        texture.path = filename;

        textures.push_back(texture);
        texturesLoaded.push_back(texture);
      }
    }
    return textures;
  }
};

Mesh processMesh(aiMesh *mesh, const aiScene *scene) {
  std::vector<Vertex> vertices;
  std::vector<unsigned> indices;
  std::vector<Texture> textures;

  for (unsigned i = 0; i < mesh->mNumVertices; i++) {
    Vertex v;

    v.position = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                  mesh->mVertices[i].z};

    v.normal = {mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z};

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

  for (unsigned i = 0; i < mesh->mNumFaces; i++) {
    aiFace face = mesh->mFaces[i];
    for (unsigned j = 0; j < face.mNumIndices; j++)
      indices.push_back(face.mIndices[j]);
  }

  // materials handled below
  return Mesh(vertices, indices, textures);
}
