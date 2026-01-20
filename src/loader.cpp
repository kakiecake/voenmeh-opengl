#include "stb_image.h"
#include "tiny_obj_loader.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>

struct Vertex {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 texcoord;
};

struct Mesh {
  GLuint vao;
  GLuint vbo;
  GLuint ebo;
  GLuint indexCount;
};

struct Texture {
  GLuint id;
};

struct Material {
  GLuint diffuseTex = 0;
};

struct SubMesh {
  GLuint vao;
  GLuint vbo;
  GLuint ebo;
  GLuint indexCount;
  int materialIndex;
};

struct Model {
  std::vector<SubMesh> submeshes;
  std::vector<Material> materials;
};

Mesh LoadOBJ(const std::string &path) {
  tinyobj::attrib_t attrib;
  std::vector<tinyobj::shape_t> shapes;
  std::vector<tinyobj::material_t> materials;
  std::string warn, err;

  tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str());

  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;

  for (const auto &shape : shapes) {
    for (const auto &idx : shape.mesh.indices) {
      Vertex v{};

      v.position = {attrib.vertices[3 * idx.vertex_index + 0],
                    attrib.vertices[3 * idx.vertex_index + 1],
                    attrib.vertices[3 * idx.vertex_index + 2]};

      if (idx.normal_index >= 0)
        v.normal = {attrib.normals[3 * idx.normal_index + 0],
                    attrib.normals[3 * idx.normal_index + 1],
                    attrib.normals[3 * idx.normal_index + 2]};

      if (idx.texcoord_index >= 0)
        v.texcoord = {attrib.texcoords[2 * idx.texcoord_index + 0],
                      1.0f - attrib.texcoords[2 * idx.texcoord_index + 1]};

      vertices.push_back(v);
      indices.push_back(static_cast<uint32_t>(indices.size()));
    }
  }

  Mesh mesh{};
  mesh.indexCount = static_cast<GLuint>(indices.size());

  glGenVertexArrays(1, &mesh.vao);
  glGenBuffers(1, &mesh.vbo);
  glGenBuffers(1, &mesh.ebo);

  glBindVertexArray(mesh.vao);

  glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
               vertices.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t),
               indices.data(), GL_STATIC_DRAW);

  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
  glEnableVertexAttribArray(0);

  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, normal));
  glEnableVertexAttribArray(1);

  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, texcoord));
  glEnableVertexAttribArray(2);

  glBindVertexArray(0);
  return mesh;
}

Texture LoadTexture(const std::string &path) {
  Texture tex{};
  glGenTextures(1, &tex.id);
  glBindTexture(GL_TEXTURE_2D, tex.id);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  int w, h, c;
  // stbi_set_flip_vertically_on_load(true);
  stbi_set_flip_vertically_on_load(false);
  unsigned char *data = stbi_load(path.c_str(), &w, &h, &c, 0);

  if (data != nullptr) {
    std::cout << "properly loaded texture from " << path << std::endl;
  }

  GLenum format = (c == 4) ? GL_RGBA : GL_RGB;

  glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE,
               data);
  glGenerateMipmap(GL_TEXTURE_2D);

  stbi_image_free(data);
  return tex;
}

Model LoadOBJWithMaterials(const std::string &objPath) {
  tinyobj::attrib_t attrib;
  std::vector<tinyobj::shape_t> shapes;
  std::vector<tinyobj::material_t> objMaterials;
  std::string warn, err;

  std::string baseDir = objPath.substr(0, objPath.find_last_of("/\\") + 1);

  tinyobj::LoadObj(&attrib, &shapes, &objMaterials, &warn, &err,
                   objPath.c_str(), baseDir.c_str());

  Model model;

  /* -------------------- Load Materials -------------------- */

  model.materials.resize(objMaterials.size());

  for (size_t i = 0; i < objMaterials.size(); ++i) {
    const auto &mat = objMaterials[i];
    if (!mat.diffuse_texname.empty()) {
      std::string normalizedPath = mat.diffuse_texname;
      std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');
      model.materials[i].diffuseTex = LoadTexture(baseDir + normalizedPath).id;
    }
  }

  /* -------------------- Build SubMeshes -------------------- */

  for (const auto &shape : shapes) {
    std::unordered_map<int, std::vector<Vertex>> materialVertices;
    std::unordered_map<int, std::vector<uint32_t>> materialIndices;

    for (size_t f = 0; f < shape.mesh.indices.size(); ++f) {
      int matID = shape.mesh.material_ids[f / 3];
      const auto &idx = shape.mesh.indices[f];

      Vertex v{};
      v.position = {attrib.vertices[3 * idx.vertex_index + 0],
                    attrib.vertices[3 * idx.vertex_index + 1],
                    attrib.vertices[3 * idx.vertex_index + 2]};

      if (idx.normal_index >= 0)
        v.normal = {attrib.normals[3 * idx.normal_index + 0],
                    attrib.normals[3 * idx.normal_index + 1],
                    attrib.normals[3 * idx.normal_index + 2]};

      if (idx.texcoord_index >= 0)
        v.texcoord = {attrib.texcoords[2 * idx.texcoord_index + 0],
                      1.0f - attrib.texcoords[2 * idx.texcoord_index + 1]};

      materialVertices[matID].push_back(v);
      materialIndices[matID].push_back(
          static_cast<uint32_t>(materialIndices[matID].size()));
    }

    for (auto &[matID, verts] : materialVertices) {
      SubMesh sub{};
      sub.materialIndex = matID;
      sub.indexCount = static_cast<GLuint>(materialIndices[matID].size());

      glGenVertexArrays(1, &sub.vao);
      glGenBuffers(1, &sub.vbo);
      glGenBuffers(1, &sub.ebo);

      glBindVertexArray(sub.vao);

      glBindBuffer(GL_ARRAY_BUFFER, sub.vbo);
      glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(),
                   GL_STATIC_DRAW);

      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sub.ebo);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                   materialIndices[matID].size() * sizeof(uint32_t),
                   materialIndices[matID].data(), GL_STATIC_DRAW);

      glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            (void *)0);
      glEnableVertexAttribArray(0);

      glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            (void *)offsetof(Vertex, normal));
      glEnableVertexAttribArray(1);

      glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            (void *)offsetof(Vertex, texcoord));
      glEnableVertexAttribArray(2);

      glBindVertexArray(0);

      model.submeshes.push_back(sub);
    }
  }

  return model;
}
