#pragma once
#include <cstdint>
#include "controller.hpp"
#include "messages.hpp"

class RequestHandler {
public:
    explicit RequestHandler(Controller& controller);

    Reply handle(const Request& request);
    
private:
    Controller& controller_;
    std::uint32_t last_sequence_ = 0;
};