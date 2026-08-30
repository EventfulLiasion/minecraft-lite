#pragma once

struct TimeRenderState {
    float timeOfDay = 0.0f;
    int moonPhase = 0;
    float ambient = DAY_AMBIENT;
    float starAlpha = 0.0f;
    float cloudShade = 1.0f;
    Vec3 skyColor = DAY_SKY_COLOR;
    Vec3 fogColor = DAY_FOG_COLOR;
};

class TimeSystem {
public:
    explicit TimeSystem(TimeMode selectedMode) : mode(selectedMode) {}

    void update(float dt) {
        if (mode != TimeMode::Dynamic) return;
        time += dt;
        int completedDay = int(time / FULL_DAY_SECONDS);
        if (completedDay > dayIndex) {
            dayIndex = completedDay;
            moonPhase = (moonPhase + 1) % 8;
        }
        time = std::fmod(time, FULL_DAY_SECONDS);
    }

    TimeRenderState renderState() const {
        float t = currentTime();
        TimeRenderState state;
        state.timeOfDay = t;
        state.moonPhase = moonPhase;

        if (t < SUNRISE_SECONDS) {
            float k = smootherStep(t / SUNRISE_SECONDS);
            state.ambient = NIGHT_AMBIENT * (1.0f - k) + DAY_AMBIENT * k;
            state.skyColor = k < 0.55f
                ? mixVec3(NIGHT_SKY_COLOR, SUNRISE_SKY_COLOR, smootherStep(k / 0.55f))
                : mixVec3(SUNRISE_SKY_COLOR, DAY_SKY_COLOR, smootherStep((k - 0.55f) / 0.45f));
            state.fogColor = k < 0.55f
                ? mixVec3(NIGHT_FOG_COLOR, SUNRISE_FOG_COLOR, smootherStep(k / 0.55f))
                : mixVec3(SUNRISE_FOG_COLOR, DAY_FOG_COLOR, smootherStep((k - 0.55f) / 0.45f));
            state.starAlpha = 1.0f - k;
            state.cloudShade = 0.48f + 0.52f * k;
        } else if (t < SUNRISE_SECONDS + DAY_SECONDS) {
            float dayT = (t - SUNRISE_SECONDS) / DAY_SECONDS;
            float warmEdge = std::max(0.0f, 1.0f - std::abs(dayT - 0.5f) * 5.5f);
            state.ambient = DAY_AMBIENT;
            state.skyColor = mixVec3(DAY_SKY_COLOR, {0.68f, 0.82f, 1.00f}, warmEdge * 0.16f);
            state.fogColor = DAY_FOG_COLOR;
            state.cloudShade = 1.0f;
        } else if (t < SUNRISE_SECONDS + DAY_SECONDS + SUNSET_SECONDS) {
            float k = smootherStep((t - SUNRISE_SECONDS - DAY_SECONDS) / SUNSET_SECONDS);
            state.ambient = DAY_AMBIENT * (1.0f - k) + NIGHT_AMBIENT * k;
            state.skyColor = k < 0.50f
                ? mixVec3(DAY_SKY_COLOR, SUNRISE_SKY_COLOR, smootherStep(k / 0.50f))
                : mixVec3(SUNRISE_SKY_COLOR, NIGHT_SKY_COLOR, smootherStep((k - 0.50f) / 0.50f));
            state.fogColor = k < 0.50f
                ? mixVec3(DAY_FOG_COLOR, SUNRISE_FOG_COLOR, smootherStep(k / 0.50f))
                : mixVec3(SUNRISE_FOG_COLOR, NIGHT_FOG_COLOR, smootherStep((k - 0.50f) / 0.50f));
            state.starAlpha = k;
            state.cloudShade = 1.0f - 0.52f * k;
        } else {
            state.ambient = NIGHT_AMBIENT;
            state.skyColor = NIGHT_SKY_COLOR;
            state.fogColor = NIGHT_FOG_COLOR;
            state.starAlpha = 1.0f;
            state.cloudShade = 0.48f;
        }
        return state;
    }

private:
    TimeMode mode = TimeMode::Dynamic;
    float time = SUNRISE_SECONDS + DAY_SECONDS * 0.25f;
    int dayIndex = 0;
    int moonPhase = 0;

    float currentTime() const {
        if (mode == TimeMode::PermanentDay) return SUNRISE_SECONDS + DAY_SECONDS * 0.5f;
        if (mode == TimeMode::PermanentNight) return SUNRISE_SECONDS + DAY_SECONDS + SUNSET_SECONDS + NIGHT_SECONDS * 0.5f;
        return time;
    }
};
