#pragma once
#include <GL/glew.h>
#include <fstream>
#include <glm/glm.hpp>
#include <iostream>
#include <sstream>
#include <string>

class Shader {
public:
  unsigned int ID;

  Shader(const char *vPath, const char *fPath) {
    std::ifstream vFile(vPath);
    std::ifstream fFile(fPath);

    std::stringstream vStream, fStream;
    vStream << vFile.rdbuf();
    fStream << fFile.rdbuf();

    std::string vCode = vStream.str();
    std::string fCode = fStream.str();

    const char *vShaderCode = vCode.c_str();
    const char *fShaderCode = fCode.c_str();

    unsigned int vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vShaderCode, nullptr);
    glCompileShader(vShader);

    unsigned int fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fShaderCode, nullptr);
    glCompileShader(fShader);

    ID = glCreateProgram();
    glAttachShader(ID, vShader);
    glAttachShader(ID, fShader);
    glLinkProgram(ID);

    glDeleteShader(vShader);
    glDeleteShader(fShader);
  }

  void use() { glUseProgram(ID); }

  void setMat4(const std::string &name, const glm::mat4 &mat) {
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE,
                       &mat[0][0]);
  }

  void setVec3(const std::string &name, const glm::vec3 &v) {
    glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, &v[0]);
  }

  void setInt(const std::string &name, const int i) {
    glUniform1i(glGetUniformLocation(ID, name.c_str()), i);
  }

  void setFloat(const std::string &name, const float i) {
    glUniform1f(glGetUniformLocation(ID, name.c_str()), i);
  }
};
