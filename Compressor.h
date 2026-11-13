#pragma once

#include <cmath>
#include "Commons.h"

/**
 * https://git.iem.at/audioplugins/IEMPluginSuite/blob/master/resources/Compressor.h
 */
class Compressor
{
private:
    float sampleRate_;
    float threshold_ = 1000.f;
    float ratio_ = 1.f, expo_ = 0.f;
    float attack_ = 0.f;
    float release_ = 0.f;

    // Internal variables
    float thrlin_ = 1.f, thrlinr_ = 1.f;
    float cteAT_ = 0.f;
    float cteRL_ = 0.f;

    // State variables
    float leftS1_ = 0.f, rightS1_ = 0.f;

public:
    Compressor(float sampleRate)
    {
        sampleRate_ = sampleRate;

        setRatio(4.f);
        setAttack(1.f);
        setRelease(100.f);
        setThreshold(-10.f);
    };
    ~Compressor()
    {

    };

    static Compressor* create(float sampleRate)
    {
        return new Compressor(sampleRate);
    }

    static void destroy(Compressor* obj)
    {
        delete obj;
    }
    
    float getThreshold()
    {
        return threshold_;
    }

    void setThreshold(float value)
    {
        if (fabs(value - threshold_) < 1.f)
        {
            return;
        }

        threshold_ = value;
        thrlin_ = Db2A(threshold_);
        thrlinr_ = 1.f / thrlin_;
    }

    float getRatio()
    {
        return ratio_;
    }

    void setRatio(float value)
    {
        ratio_ = value;
        expo_ = 1.f / ratio_ - 1.f;
    }

    void setAttack(float value)
    {
        attack_ = value;
        cteAT_ = exp (-2.f * M_PI * 1000.f / attack_ / sampleRate_);
    }

    void setRelease(float value)
    {
        release_ = value;
        cteRL_ = exp (-2.f * M_PI * 1000.f / release_ / sampleRate_);
    }

    float process(float input)
    {
        float leftSideInput = fabs(input);

        // Ballistics filter and envelope generation
        float leftCte = (leftSideInput >= leftS1_ ? cteAT_ : cteRL_);
        float leftEnv = leftSideInput + leftCte * (leftS1_ - leftSideInput);
        leftS1_ = leftEnv;

        // Compressor transfer function
        float leftCv = (leftEnv <= thrlin_ ? 1.f : fast_powf(leftEnv * thrlinr_, expo_));

        // Processing
        return input * leftCv;
    }

    // process one stereo sample
    inline void processStereo(float &left, float &right)
    {
        // Detector (peak)
        float leftSideInput = abs(left);
        float rightSideInput = abs(right);

        // Ballistics filter and envelope generation
        float leftCte = (leftSideInput >= leftS1_ ? cteAT_ : cteRL_);
        float leftEnv = leftSideInput + leftCte * (leftS1_ - leftSideInput);
        leftS1_ = leftEnv;

        float rightCte = (rightSideInput >= rightS1_ ? cteAT_ : cteRL_);
        float rightEnv = rightSideInput + rightCte * (rightS1_ - rightSideInput);
        rightS1_ = rightEnv;

        // Compressor transfer function
        float leftCv = (leftEnv <= thrlin_ ? 1.f : fast_powf(leftEnv / thrlin_, expo_));
        float rightCv = (rightEnv <= thrlin_ ? 1.f : fast_powf(rightEnv / thrlin_, expo_));

        // Processing
        left *= leftCv;
        right *= rightCv;
    }

	// process a block of samples
    void process(AudioBuffer &input, AudioBuffer &output)
    {
        int size = input.getSize();
        FloatArray leftIn = input.getSamples(0);
        FloatArray rightIn = input.getSamples(1);
        FloatArray leftOut = output.getSamples(0);
        FloatArray rightOut = output.getSamples(1);

        for (int i = 0; i < size; i++)
        {
            float left = leftIn[i];
            float right = rightIn[i];
            processStereo(left, right);
            leftOut[i] = left;
            rightOut[i] = right;
        }
    }
};
