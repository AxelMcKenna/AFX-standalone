#include "BrowseInput.h"
#include <alsa/asoundlib.h>
#include <cstring>

namespace deck {
namespace {
// From the DDJ-FLX4 mapping that ships with Mixxx: 0xB6 0x40 is BROWSE turned,
// 0x96 0x41 and 0x42 BROWSE pressed, 0x96 0x46 and 0x47 the two LOAD buttons.
constexpr int kChannel = 6, kTurn = 0x40, kPress = 0x41, kShiftPress = 0x42, kLoad1 = 0x46, kLoad2 = 0x47;
} // namespace

BrowseInput::~BrowseInput() {
    if (sequencer)
        snd_seq_close(sequencer);
}

void BrowseInput::connect() {
    if (!sequencer) {
        if (snd_seq_open(&sequencer, "default", SND_SEQ_OPEN_INPUT, SND_SEQ_NONBLOCK) < 0) {
            sequencer = nullptr;
            return;
        }
        snd_seq_set_client_name(sequencer, "afx-deck");
        port = snd_seq_create_simple_port(sequencer, "browse", SND_SEQ_PORT_CAP_WRITE,
                                          SND_SEQ_PORT_TYPE_APPLICATION);
    }
    snd_seq_client_info_t* client;
    snd_seq_port_info_t* source;
    snd_seq_client_info_alloca(&client);
    snd_seq_port_info_alloca(&source);
    snd_seq_client_info_set_client(client, -1);
    while (snd_seq_query_next_client(sequencer, client) >= 0) {
        if (!std::strstr(snd_seq_client_info_get_name(client), device.c_str()))
            continue;
        snd_seq_port_info_set_client(source, snd_seq_client_info_get_client(client));
        snd_seq_port_info_set_port(source, -1);
        while (snd_seq_query_next_port(sequencer, source) >= 0)
            // Fails harmlessly if this port is already connected.
            if (snd_seq_port_info_get_capability(source) & SND_SEQ_PORT_CAP_SUBS_READ)
                snd_seq_connect_from(sequencer, port, snd_seq_port_info_get_client(source),
                                     snd_seq_port_info_get_port(source));
    }
}

BrowseInput::Seen BrowseInput::poll(double now) {
    // Repeated, so that unplugging the controller needs no special handling.
    if (now >= nextConnect) {
        connect();
        nextConnect = now + 2;
    }
    Seen seen;
    snd_seq_event_t* event = nullptr;
    while (sequencer && snd_seq_event_input(sequencer, &event) >= 0 && event) {
        if (event->type == SND_SEQ_EVENT_CONTROLLER && event->data.control.channel == kChannel)
            seen.browsed |= event->data.control.param == kTurn;
        if (event->type == SND_SEQ_EVENT_NOTEON && event->data.note.channel == kChannel &&
            event->data.note.velocity > 0) {
            const int note = event->data.note.note;
            seen.browsed |= note == kPress || note == kShiftPress;
            seen.loaded |= note == kLoad1 || note == kLoad2;
        }
    }
    return seen;
}
} // namespace deck
