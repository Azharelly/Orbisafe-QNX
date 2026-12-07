    #include "request_handler.hpp"
    #include <cstring>
    #include <string>
    #include "validator.hpp"

    RequestHandler::RequestHandler(Controller& controller) : controller_(controller) {}

    Reply RequestHandler::handle(const Request& request){
        
        Reply reply;
        reply.sequence = request.sequence;
        reply.status = status_ok;
        reply.valid = 0;

        if(request.sequence <= last_sequence_){
            reply.status = status_old_sequence;
        }
        else{
            last_sequence_ = request.sequence;

            if(request.type ==msg_reading){
                const void* end = std::memchr(request.raw, '\0', raw_size);
                const std::size_t length = 
                    end ? static_cast<const char*>(end) - request.raw : raw_size;
                const std::string text(request.raw, length);
                const result reading = validateReading(text);
                controller_.onReading(reading, request.timestamp_ms);

                if(reading.reason ==reasons::ok){
                    reply.valid = 1;
                }
            }
            else if(request.type == msg_reset){
                controller_.onReset();
            }
            else{
                reply.status = status_unknown_type;
            }
        }

        reply.state = static_cast<std::uint16_t>(controller_.state());
        reply.command = static_cast<std::uint16_t>(controller_.command());
        return reply;
    }
