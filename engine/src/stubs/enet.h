// frank-redneck: EDuke32 engine header with no counterpart in JFBuild (the
// classic renderer, no network): what the game needs of it is in compat.h
#pragma once
#include <stdint.h>
/* no network (NETCODE_DISABLE): net.h declares its ENet globals regardless */
typedef struct _ENetHost ENetHost;
typedef struct _ENetPeer ENetPeer;
typedef struct _ENetEvent ENetEvent;
typedef struct _ENetPacket ENetPacket;
typedef uint16_t enet_uint16;
typedef uint32_t enet_uint32;
