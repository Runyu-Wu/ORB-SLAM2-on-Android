#ifndef PANGOLIN_WRAPPER_H
#define PANGOLIN_WRAPPER_H

#ifdef NO_PANGOLIN
// 如果没有Pangolin，提供空的实现
namespace pangolin {
    struct OpenGlMatrix {
        float m[16];
        void SetIdentity() {
            for(int i = 0; i < 16; i++) m[i] = 0;
            m[0] = m[5] = m[10] = m[15] = 1.0f;
        }
    };
    
    // 空的函数实现
    inline void CreateWindowAndBind(const char*, int, int) {}
    inline void FinishFrame() {}
    inline void glClear(unsigned int) {}
    inline void glClearColor(float, float, float, float) {}
}

#define PANGOLIN_AVAILABLE false
#else
// 有Pangolin时正常包含
#include <pangolin/pangolin.h>
#define PANGOLIN_AVAILABLE true
#endif

#endif // PANGOLIN_WRAPPER_H