/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_audio_channel_agent_h_
#define mozilla_dom_audio_channel_agent_h_

#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIAudioChannelAgent.h"
#include "nsIWeakReferenceUtils.h"

class nsPIDOMWindowInner;
class nsPIDOMWindowOuter;

namespace mozilla::dom {

class AudioPlaybackConfig;

/* Header file */
class AudioChannelAgent : public nsIAudioChannelAgent,
                          public nsIAudioChannelAgent153 {
 public:
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_NSIAUDIOCHANNELAGENT153

  // nsIAudioChannelAgent (52) members whose signature differs from the
  // nsIAudioChannelAgent153 ones; NotifyStoppedPlaying and
  // NotifyStartedAudible serve both interfaces.
  NS_IMETHOD GetAudioChannelType(int32_t* aAudioChannelType) override;
  NS_IMETHOD Init(mozIDOMWindow* aWindow, int32_t aChannelType,
                  nsIAudioChannelAgentCallback* aCallback) override;
  NS_IMETHOD InitWithWeakCallback(
      mozIDOMWindow* aWindow, int32_t aChannelType,
      nsIAudioChannelAgentCallback* aCallback) override;
  NS_IMETHOD NotifyStartedPlaying(AudioPlaybackConfig* aConfig,
                                  uint8_t aAudible) override;

  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(AudioChannelAgent,
                                           nsIAudioChannelAgent)

  AudioChannelAgent();

  // nsIAudioChannelAgentCallback MUST call this function after calling
  // NotifyStartedPlaying() to require the initial update for
  // volume/suspend/audio-capturing which might set before starting the agent.
  // Ex. starting the agent in a tab which has been muted before, so the agent
  // should apply mute state to its callback.
  void PullInitialUpdate();

  uint64_t WindowID() const;

  bool IsWindowAudioCapturingEnabled() const;
  bool IsPlayingStarted() const;

 private:
  virtual ~AudioChannelAgent();

  friend class AudioChannelService;
  void WindowVolumeChanged(float aVolume, bool aMuted);
  void WindowSuspendChanged(nsSuspendedTypes aSuspend);
  void WindowAudioCaptureChanged(uint64_t aInnerWindowID, bool aCapture);

  nsPIDOMWindowOuter* Window() const { return mWindow; }
  uint64_t InnerWindowID() const;
  AudioPlaybackConfig GetMediaConfig() const;

  // Returns mCallback if that's non-null, or otherwise tries to get an
  // nsIAudioChannelAgentCallback out of mWeakCallback.
  already_AddRefed<nsIAudioChannelAgentCallback> GetCallback();

  nsresult InitInternal(nsPIDOMWindowInner* aWindow,
                        nsIAudioChannelAgentCallback* aCallback,
                        bool aUseWeakRef);
  // nsIAudioChannelAgent (52) init: validates and records the channel type.
  nsresult InitWithChannelType(nsPIDOMWindowInner* aWindow,
                               int32_t aChannelType,
                               nsIAudioChannelAgentCallback* aCallback,
                               bool aUseWeakRef);

  void Shutdown();

  nsresult FindCorrectWindow(nsPIDOMWindowInner* aWindow);

  nsCOMPtr<nsPIDOMWindowOuter> mWindow;
  nsCOMPtr<nsIAudioChannelAgentCallback> mCallback;

  nsWeakPtr mWeakCallback;

  // nsIAudioChannelAgent::AUDIO_AGENT_CHANNEL_* given to the 52 init() (or
  // AUDIO_AGENT_CHANNEL_NORMAL after a 153 init()).
  int32_t mAudioChannelType;
  uint64_t mInnerWindowID;
  bool mIsRegToService;
};

}  // namespace mozilla::dom

#endif
