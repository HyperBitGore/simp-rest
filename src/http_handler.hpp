#pragma once

#include "http.hpp"
namespace simp {

    class handler {
        private:

        public:
        handler () = delete;
        static http handle_req ();
    };

}