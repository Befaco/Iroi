#ifndef __Iroi_1_0_0Patch_hpp__
#define __Iroi_1_0_0Patch_hpp__

#include "Commons.h"
#include "Ui.h"
#include "Clock.h"

class Iroi_1_0_0Patch : public Patch {
private:
    Ui* ui_;
    Iroi* iroi_;
    Clock* clock_;

    PatchCtrls patchCtrls{};
    PatchCvs patchCvs{};
    PatchState patchState{};

public:
    Iroi_1_0_0Patch()
    {
        patchState.sampleRate = getSampleRate();
        patchState.blockRate = getBlockRate();
        patchState.blockSize = getBlockSize();
        ui_ = Ui::create(&patchCtrls, &patchCvs, &patchState);
        iroi_ = Iroi::create(&patchCtrls, &patchCvs, &patchState);
        clock_ = Clock::create(&patchCtrls, &patchState);
    }
    ~Iroi_1_0_0Patch()
    {
        Iroi::destroy(iroi_);
        Ui::destroy(ui_);
        Clock::destroy(clock_);
    }



    void buttonChanged(PatchButtonId bid, uint16_t value, uint16_t samples) override
    {
        ui_->ProcessButton(bid, value, samples);
    }

    void processMidi(MidiMessage msg) override
    {
        ui_->ProcessMidi(msg);
    }

    void processAudio(AudioBuffer& buffer) override
    {
        ui_->Poll();
        clock_->Process();
        iroi_->Process(buffer);
    }

    // Per-sample alternative to processAudio(): start each block with beginBlock(), then
    // call processSample() for each sample (a total of getBlockSize() times), and finally call endBlock()
    void beginBlock()
    {
        ui_->Poll();
        clock_->Process();
        iroi_->BeginBlock();
    }

    inline void processSample(float &left, float &right)
    {
        iroi_->ProcessSample(left, right);
    }

    void endBlock()
    {
        iroi_->EndBlock();
    }


    void updateSampleRateBlockSize(float newSampleRate, int blockSize) 
    {
        patchState.sampleRate = newSampleRate;        
        patchState.blockSize = blockSize;
        patchState.blockRate = newSampleRate / blockSize;

        // destroy and recreate Oneiroi, clock and UI
        Iroi::destroy(iroi_);
        iroi_ = Iroi::create(&patchCtrls, &patchCvs, &patchState);

        Clock::destroy(clock_);
        clock_ = Clock::create(&patchCtrls, &patchState);

        // causing hard to debug memory issues, ui not strongly affected by sample rates so leave for now
        // Ui::destroy(ui_);
        // ui_ = Ui::create(&patchCtrls, &patchCvs, &patchState);
    }

    PatchCtrls* getPatchCtrls() { return &patchCtrls; }
    PatchCvs* getPatchCvs() { return &patchCvs; }
    PatchState* getPatchState() { return &patchState; }
    Iroi* getIroi() { return iroi_; }
    Ui* getUi() { return ui_; }

};

#endif // __Iroi_1_0_0Patch_hpp__
