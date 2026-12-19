#pragma once

#include "image.h"

namespace qlocktoo {
    class Transition {
        protected:
            Transition(const Image &from, const Image &to) : from(from), to(to) {};
            Image from;
            Image to;
        
        public:
            virtual void update() = 0;
            virtual bool isDone() = 0;
    };
}
