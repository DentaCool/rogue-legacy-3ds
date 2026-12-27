/* Port of DS2DEngine/src/GameObjs/FrameSoundObj.cs: a sound played each time
 * an animation reaches a frame (footsteps, gallops). */
#ifndef DS2D_FRAME_SOUND_OBJ_H
#define DS2D_FRAME_SOUND_OBJ_H

#include "../Audio/Audio.h"

namespace DS2DEngine
{

class FrameSoundObj
{
public:
	void Update(int currentFrame, int frame, float distance, const char *cue, const char *cue2 = nullptr, const char *cue3 = nullptr)
	{
		if (!m_soundPlaying && currentFrame == frame)
			Audio::PlaySound3D(distance, cue, cue2, cue3);
		m_soundPlaying = currentFrame == frame;
	}

private:
	bool m_soundPlaying = false;
};

} // namespace DS2DEngine

#endif
