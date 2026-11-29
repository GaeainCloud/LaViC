#include "Shader.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <QOpenGLExtraFunctions>
Shader::Shader(QOpenGLExtraFunctions *_QOpenGLExtraFunctions)
	:m_QOpenGLExtraFunctions(_QOpenGLExtraFunctions)
{
    ID = 0;
}

Shader::Shader(QOpenGLExtraFunctions *_QOpenGLExtraFunctions,const char *vertexPath, const char *fragmentPath, const char* geometryPath)
	: m_QOpenGLExtraFunctions(_QOpenGLExtraFunctions)
{
    load(vertexPath, fragmentPath, geometryPath);
}

void Shader::load(const char *vertexPath, const char *fragmentPath, const char* geometryPath)
{
    // 1. retrieve the vertex/fragment source code from filePath
    std::string vertexCode = readShaderFile(vertexPath);
    std::string fragmentCode = readShaderFile(fragmentPath);
    const char* vShaderCode = vertexCode.c_str();
    const char * fShaderCode = fragmentCode.c_str();

    std::string geometryCode;
    if(nullptr != geometryPath)
    {
        geometryCode = readShaderFile(geometryPath);
    }
    // 2. compile shaders
    unsigned int vertex, fragment;
    // vertex shader
    vertex = m_QOpenGLExtraFunctions->glCreateShader(GL_VERTEX_SHADER);
	m_QOpenGLExtraFunctions->glShaderSource(vertex, 1, &vShaderCode, NULL);
	m_QOpenGLExtraFunctions->glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    // fragment Shader
    fragment = m_QOpenGLExtraFunctions->glCreateShader(GL_FRAGMENT_SHADER);
	m_QOpenGLExtraFunctions->glShaderSource(fragment, 1, &fShaderCode, NULL);
	m_QOpenGLExtraFunctions->glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    unsigned int geometry;
    if(geometryPath != nullptr)
    {
        const char * gShaderCode = geometryCode.c_str();
        geometry = m_QOpenGLExtraFunctions->glCreateShader(GL_GEOMETRY_SHADER);
		m_QOpenGLExtraFunctions->glShaderSource(geometry, 1, &gShaderCode, NULL);
		m_QOpenGLExtraFunctions->glCompileShader(geometry);
        checkCompileErrors(geometry, "GEOMETRY");
    }
    // shader Program
    ID = m_QOpenGLExtraFunctions->glCreateProgram();
	m_QOpenGLExtraFunctions->glAttachShader(ID, vertex);
	m_QOpenGLExtraFunctions->glAttachShader(ID, fragment);
    if(geometryPath != nullptr)
    {
		m_QOpenGLExtraFunctions->glAttachShader(ID, geometry);
    }
	m_QOpenGLExtraFunctions->glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");
    // delete the shaders as they're linked into our program now and no longer necessary
	m_QOpenGLExtraFunctions->glDeleteShader(vertex);
	m_QOpenGLExtraFunctions->glDeleteShader(fragment);
    if(geometryPath != nullptr)
    {
		m_QOpenGLExtraFunctions->glDeleteShader(geometry);
    }
}

void Shader::use()
{
	m_QOpenGLExtraFunctions->glUseProgram(ID);
}

void Shader::unuse()
{
	m_QOpenGLExtraFunctions->glUseProgram(0);
}

void Shader::enableVertexAttribArray(const std::string &name)
{
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(m_QOpenGLExtraFunctions->glGetAttribLocation(ID, name.c_str()));
}

void Shader::disableVertexAttribArray(const std::string &name)
{
	m_QOpenGLExtraFunctions->glDisableVertexAttribArray(m_QOpenGLExtraFunctions->glGetAttribLocation(ID, name.c_str()));
}

void Shader::setBool(const std::string &name, bool value)
{
	m_QOpenGLExtraFunctions->glUniform1i(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), (int)value);
}
void Shader::setInt(const std::string &name, int value)
{
	m_QOpenGLExtraFunctions->glUniform1i(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setFloat(const std::string &name, float value)
{
	m_QOpenGLExtraFunctions->glUniform1f(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setVec2(const std::string &name, const glm::vec2 &value)
{
	m_QOpenGLExtraFunctions->glUniform2fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}
void Shader::setVec2(const std::string &name, float x, float y)
{
	m_QOpenGLExtraFunctions->glUniform2f(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), x, y);
}
void Shader::setVec3(const std::string &name, const glm::vec3 &value)
{
	m_QOpenGLExtraFunctions->glUniform3fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}
void Shader::setVec3(const std::string &name, float x, float y, float z)
{
	m_QOpenGLExtraFunctions->glUniform3f(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), x, y, z);
}
void Shader::setVec4(const std::string &name, const glm::vec4 &value)
{
	m_QOpenGLExtraFunctions->glUniform4fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}
void Shader::setVec4(const std::string &name, float x, float y, float z, float w)
{
	m_QOpenGLExtraFunctions->glUniform4f(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), x, y, z, w);
}
void Shader::setVertexAttribPointer(const std::string &name, float *value)
{
	m_QOpenGLExtraFunctions->glVertexAttribPointer(m_QOpenGLExtraFunctions->glGetAttribLocation(ID, name.c_str()), 2, GL_FLOAT, false, sizeof(float)*2, value);

}
void Shader::setMat2(const std::string &name, const glm::mat2 &mat)
{
	m_QOpenGLExtraFunctions->glUniformMatrix2fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}
void Shader::setMat3(const std::string &name, const glm::mat3 &mat)
{
	m_QOpenGLExtraFunctions->glUniformMatrix3fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}
void Shader::setMat4(const std::string &name, const glm::mat4 &mat)
{
	m_QOpenGLExtraFunctions->glUniformMatrix4fv(m_QOpenGLExtraFunctions->glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}


unsigned int Shader::program()
{
    return ID;
}

void Shader::getVersion()
{
    const GLubyte *renderer = glGetString( GL_RENDERER );
    const GLubyte *vendor = glGetString( GL_VENDOR );
    const GLubyte *version = glGetString( GL_VERSION );
    const GLubyte *glslVersion =
        glGetString( GL_SHADING_LANGUAGE_VERSION );
    GLint major, minor;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    std::cout<< "GL Vendor    :" << vendor << std::endl;
    std::cout<< "GL Renderer  : " << renderer << std::endl;
    std::cout<< "GL Version (string)  : " << version << std::endl;
    std::cout<< "GL Version (integer) : " << major << "." << minor << std::endl;
    std::cout<< "GLSL Version : " << glslVersion << std::endl;
}

std::string Shader::readShaderFile(const char *path)
{
    // 1. retrieve the vertex/fragment source code from filePath
    std::string sCode;
    std::ifstream file;
    // ensure ifstream objects can throw exceptions:
    file.exceptions (std::ifstream::failbit | std::ifstream::badbit);
    try
    {
        // open files
        file.open(path);
        std::stringstream vShaderStream, fShaderStream;
        // read file's buffer contents into streams
        vShaderStream << file.rdbuf();
        // close file handlers
        file.close();
        // convert stream into string
        sCode   = vShaderStream.str();
    }
    catch (std::ifstream::failure& e)
    {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ: " << e.what() << std::endl;
    }
    return sCode;
}

void Shader::checkCompileErrors(unsigned int shader, std::string type)
{
    int success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
		m_QOpenGLExtraFunctions->glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            GLint logLen;
            //得到编译日志长度
			m_QOpenGLExtraFunctions->glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&logLen);
            if (logLen > 0)
            {
                char *log = (char *)malloc(logLen);
                GLsizei written;
                //得到日志信息并输出
				m_QOpenGLExtraFunctions->glGetShaderInfoLog(shader,logLen,&written,log);
                std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
                free(log);//释放空间
            }
        }
    }
    else
    {
		m_QOpenGLExtraFunctions->glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            GLint logLen;
			m_QOpenGLExtraFunctions->glGetProgramiv(shader,GL_INFO_LOG_LENGTH,
                &logLen);
            if (logLen > 0)
            {
                char *infoLog = (char *)malloc(logLen);
                GLsizei written;
				m_QOpenGLExtraFunctions->glGetProgramInfoLog(shader,logLen,
                    &written,infoLog);
                std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
                free(infoLog);
			}
		}
	}
}
