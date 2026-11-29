#ifndef SHADER_H
#define SHADER_H
#include <string>

#ifdef USING_QT_OPENGL_FUNCTION
#include<QOpenGLFunctions_3_3_Compatibility>
#else
#include <glad/glad.h>
#endif
#include <glm/glm.hpp>


#include "gaeactor_presentation_global.h"
class QOpenGLExtraFunctions;
class GAEACTOR_PRESENTATION_EXPORT Shader
{
public:
    unsigned int ID;
    Shader(QOpenGLExtraFunctions *_QOpenGLExtraFunctions);
    Shader(QOpenGLExtraFunctions *_QOpenGLExtraFunctions, const char* vertexPath, const char* fragmentPath, const char* geometryPath = nullptr);
    void load(const char* vertexPath, const char* fragmentPath, const char* geometryPath = nullptr);
    void use();
    void unuse();


	void enableVertexAttribArray(const std::string &name);
	void disableVertexAttribArray(const std::string &name);

    // utility uniform functions
    // ------------------------------------------------------------------------
    void setBool(const std::string &name, bool value);
    void setInt(const std::string &name, int value) ;
    void setFloat(const std::string &name, float value) ;
    void setVec2(const std::string &name, const glm::vec2 &value) ;
    void setVec2(const std::string &name, float x, float y) ;
    // ------------------------------------------------------------------------
    void setVec3(const std::string &name, const glm::vec3 &value) ;
    void setVec3(const std::string &name, float x, float y, float z) ;
    // ------------------------------------------------------------------------
    void setVec4(const std::string &name, const glm::vec4 &value) ;
    void setVec4(const std::string &name, float x, float y, float z, float w) ;
	// ------------------------------------------------------------------------
	void setVertexAttribPointer(const std::string &name, float *value);
	// ------------------------------------------------------------------------
    void setMat2(const std::string &name, const glm::mat2 &mat) ;
    void setMat3(const std::string &name, const glm::mat3 &mat) ;
    void setMat4(const std::string &name, const glm::mat4 &mat) ;
    unsigned int program();
    void getVersion();
private:
    std::string readShaderFile(const char* path);
    void checkCompileErrors(unsigned int shader, std::string type);

	QOpenGLExtraFunctions *m_QOpenGLExtraFunctions;
};
#endif
