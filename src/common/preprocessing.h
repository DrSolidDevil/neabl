#ifndef COMMON_PREPROCESSING_H
#define COMMON_PREPROCESSING_H
// Preprocessing utilities

#define PREPRO_STRINGIFY(x) #x
// Macro arguments are not expanded so to for example to get the string for __LINE__
// you need to first expand __LINE__ to its numeric form then stringify it
#define PREPRO_TOSTRING(x) PREPRO_STRINGIFY(x)

#endif
