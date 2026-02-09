#pragma once
#include <string>

namespace VianaEdge::Domain::Interfaces {

    // THE CONTRACT
    class ICommChannel {
    public:
        virtual ~ICommChannel() = default;

        virtual bool Connect() = 0;
        virtual void Disconnect() = 0;
        virtual bool IsConnected() = 0;
        virtual bool Publish(const std::string& topic, const std::string& payload) = 0;
        virtual void Subscribe(const std::string& topic) = 0;
    };

}