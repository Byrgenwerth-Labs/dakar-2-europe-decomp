// anim_scene.h -- the cameras of an animated scene

#ifndef ANIM_SCENE_H
#define ANIM_SCENE_H

/*
================
SceneCameraGetQtn

The rotation of a camera in a frame
================
*/
static inline void SceneCameraGetQtn(sQtn *pQtn, s32 frame, sSceneCamera *pSceneCam)    // our name
{
    if (pSceneCam->flags & SCENE_CAMERA_COMPRESSED) {
        Qtn_Decompress(pQtn, pSceneCam->pFrameCompQtn[frame]);
    } else {
        *pQtn = pSceneCam->pFrameQtn[frame];
    }
}

#endif
