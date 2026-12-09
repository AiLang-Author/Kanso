#pragma once

/* A chunk with this flag is codec extradata, not a media packet.
 * B_MEDIA_KEY_FRAME is 0x1. This bit is outside the flags the kit sets.
 */
enum { kRenkuExtradataChunk = 0x40000000 };
