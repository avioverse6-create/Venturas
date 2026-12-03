package com.venturas.game;

import android.app.NativeActivity;
import android.os.Bundle;
import android.view.View;
import android.content.pm.ActivityInfo;
import android.content.res.AssetFileDescriptor;
import android.media.AudioAttributes;
import android.media.SoundPool;
import java.io.IOException;

public final class MainActivity extends NativeActivity {
    private SoundPool soundPool;
    private int stepStoneA, stepStoneB, birds;
    private int ambientStream;
    private boolean audioReady;
    private boolean alternateStep;

    private void enterImmersiveMode() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
        );
    }

    private int loadSound(String name) {
        try (AssetFileDescriptor afd = getAssets().openFd(name)) {
            return soundPool.load(afd, 1);
        } catch (IOException e) {
            return 0;
        }
    }

    private void initGameAudio() {
        AudioAttributes attributes = new AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_GAME)
            .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
            .build();
        soundPool = new SoundPool.Builder()
            .setMaxStreams(5)
            .setAudioAttributes(attributes)
            .build();
        soundPool.setOnLoadCompleteListener((pool, sampleId, status) -> {
            if (status == 0 && sampleId == birds && ambientStream == 0) {
                ambientStream = pool.play(birds, 0.16f, 0.16f, 1, -1, 1.0f);
            }
            if (status == 0 && sampleId == stepStoneA) audioReady = true;
        });
        stepStoneA = loadSound("sounds/footstep_stone_a.ogg");
        stepStoneB = loadSound("sounds/footstep_stone_b.ogg");
        birds = loadSound("sounds/ambience_birds.ogg");
    }

    // Called by the native game loop only when the player is walking/running.
    public void playFootstep(boolean sand) {
        if (soundPool == null || !audioReady) return;
        int sound = alternateStep ? stepStoneB : stepStoneA;
        alternateStep = !alternateStep;
        if (sound != 0) soundPool.play(sound, 0.62f, 0.62f, 2, 0, 0.94f + (alternateStep ? 0.04f : 0.0f));
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        enterImmersiveMode();
        initGameAudio();
    }

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) enterImmersiveMode();
    }

    @Override protected void onDestroy() {
        if (soundPool != null) {
            if (ambientStream != 0) soundPool.stop(ambientStream);
            soundPool.release();
            soundPool = null;
        }
        super.onDestroy();
    }
}
