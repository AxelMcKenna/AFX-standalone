#pragma once
#include <string>

typedef struct _snd_seq snd_seq_t;

namespace deck {
// Listens to the controller alongside Mixxx, only to know when the library is wanted.
class BrowseInput {
  public:
    explicit BrowseInput(std::string deviceName) : device(std::move(deviceName)) {}
    ~BrowseInput();
    BrowseInput(const BrowseInput&) = delete;
    BrowseInput& operator=(const BrowseInput&) = delete;

    struct Seen {
        bool browsed{}, loaded{};
    };
    Seen poll(double now);

  private:
    void connect();
    std::string device;
    snd_seq_t* sequencer{};
    int port{-1};
    double nextConnect{};
};
} // namespace deck
