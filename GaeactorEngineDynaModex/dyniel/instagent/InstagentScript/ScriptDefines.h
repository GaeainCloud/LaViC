#ifndef SCRIPTDEFINES_H
#define SCRIPTDEFINES_H

#include <QByteArray>
#include <QString>

#define def_sfx_extract_integer \
\
    auto sfx_extract_integer = [&parameters](int index){ \
              int intrvl;\
              generic_type& gt = parameters[index];\
              if (gt.type == generic_type::e_scalar) {\
                  scalar_t x(gt);\
                  auto ok = x.to_int(intrvl);\
                  if (!ok) {\
                      return 0;\
              } else {\
                      return intrvl;\
              }\
          }\
              return 0;\
      };\



#define def_sfx_extract_number \
\
    auto sfx_extract_number = [&parameters](int index){ \
              generic_type& gt = parameters[index];\
              if (gt.type == generic_type::e_scalar) {\
                return scalar_t(gt)();\
              }\
              return 0.0;\
      };\



#define def_sfx_extract_vector \
    auto sfx_extract_vector = [&parameters](int index, bool& ok){ \
        generic_type& gt = parameters[index]; \
        if (gt.type == generic_type::e_vector) { \
            vector_t vector(gt); \
            ok = true; \
            return vector; \
        } \
        ok = false; \
        return vector_t(gt); \
    }; \





#define def_sfx_extract_qstring \
    auto sfx_extract_qstring = [&parameters](int index){ \
              generic_type& gt = parameters[index];\
              if (gt.type == generic_type::e_string) {\
                  std::string statename;\
                  string_t string(gt);\
                  for (std::size_t i = 0; i < string.size(); ++i)\
              {\
                      statename += string[i];\
              }\
                  return QString(statename.c_str());\
          }\
              return QString();\
      };\
\

#define def_sfx_extract_qba \
    auto sfx_extract_qba = [&parameters](int index){ \
              generic_type& gt = parameters[index];\
              if (gt.type == generic_type::e_string) {\
                  std::string statename;\
                  string_t string(gt);\
                  for (std::size_t i = 0; i < string.size(); ++i)\
              {\
                      statename += string[i];\
              }\
                  return QByteArray(statename.c_str());\
          }\
              return QByteArray();\
      };\
\
 \


#define sfx_get_agent \
this->get_mimo_func_accessible_agent() \
\
 \



#endif // SCRIPTDEFINES_H
