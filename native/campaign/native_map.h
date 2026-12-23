#pragma once
#include <stdint.h>
/* Pure native-map conversion. No renderer state or extra GBA arena required.
 * This is not yet wired into selectDungeon: art and save adapters must land first. */
int campaignExpandNative(unsigned floor,const uint8_t macros[1600],uint8_t cells[6400],uint16_t pieces[6400]);
int campaignNearestOpen(const uint8_t cells[6400],int x,int y);
unsigned campaignRegion(unsigned floor);
/* 0: not a door, 1: left orientation, 2: right orientation. */
unsigned campaignDoorOrientation(unsigned region,unsigned piece);
