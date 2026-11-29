use crate::{DeltaFrame, ReplayRecorder};
use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq, Eq, Default)]
#[serde(rename_all = "snake_case")]
pub enum PlaybackState {
    #[default]
    Stopped,
    Playing,
    Paused,
}

impl PlaybackState {
    pub fn as_str(self) -> &'static str {
        match self {
            Self::Stopped => "stopped",
            Self::Playing => "playing",
            Self::Paused => "paused",
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ReviewSession {
    pub record_sig: Option<String>,
    pub simid: Option<String>,
    pub loaded: bool,
    pub loaded_review_bytes: usize,
    pub control_count: usize,
    pub last_ctrltype: Option<String>,
    pub last_ctrlparam: Option<String>,
    pub playback_state: PlaybackState,
    pub current_frame_index: usize,
    pub playback_speed: f64,
    pub total_frames: usize,
}

impl ReviewSession {
    pub fn mark_loaded(&mut self, simid: Option<String>, review_bytes: usize) {
        self.simid = simid;
        self.loaded = true;
        self.loaded_review_bytes = review_bytes;
        self.playback_state = PlaybackState::Stopped;
        self.current_frame_index = 0;
        if self.playback_speed <= 0.0 {
            self.playback_speed = 1.0;
        }
    }

    pub fn apply_control(
        &mut self,
        simid: Option<String>,
        record_sig: Option<String>,
        ctrltype: impl Into<String>,
        ctrlparam: impl Into<String>,
    ) {
        self.simid = simid;
        self.record_sig = record_sig;
        self.control_count += 1;
        let ctrltype = ctrltype.into();
        let ctrlparam = ctrlparam.into();
        self.last_ctrltype = Some(ctrltype.clone());
        self.last_ctrlparam = Some(ctrlparam.clone());

        match ctrltype.as_str() {
            "prgctrl" => {
                if let Ok(speed) = ctrlparam.parse::<f64>() {
                    if speed.is_finite() && speed > 0.0 {
                        self.playback_speed = speed;
                    }
                }
            }
            "processctrl" => match ctrlparam.as_str() {
                "start" | "resume" | "play" => self.play(),
                "pause" => self.pause(),
                "stop" => self.stop(),
                _ => {}
            },
            _ => {}
        }
    }

    pub fn set_total_frames(&mut self, total_frames: usize) {
        self.total_frames = total_frames;
        if total_frames == 0 {
            self.current_frame_index = 0;
            self.playback_state = PlaybackState::Stopped;
            return;
        }

        self.current_frame_index = self.current_frame_index.min(total_frames - 1);
        if self.playback_speed <= 0.0 {
            self.playback_speed = 1.0;
        }
    }

    pub fn seek_to_frame(&mut self, index: usize) {
        if self.total_frames == 0 {
            self.current_frame_index = 0;
        } else {
            self.current_frame_index = index.min(self.total_frames - 1);
        }
    }

    pub fn play(&mut self) {
        if self.total_frames > 0 {
            self.playback_state = PlaybackState::Playing;
        }
    }

    pub fn pause(&mut self) {
        if self.playback_state == PlaybackState::Playing {
            self.playback_state = PlaybackState::Paused;
        }
    }

    pub fn stop(&mut self) {
        self.playback_state = PlaybackState::Stopped;
        self.current_frame_index = 0;
    }

    pub fn current_frame(&self, recorder: &ReplayRecorder) -> Option<DeltaFrame> {
        if self.playback_state == PlaybackState::Stopped {
            return None;
        }

        recorder.frame(self.current_frame_index)
    }

    pub fn advance(&mut self, recorder: &ReplayRecorder) -> Option<DeltaFrame> {
        if self.playback_state == PlaybackState::Stopped || self.total_frames == 0 {
            return None;
        }

        if self.current_frame_index + 1 < self.total_frames {
            self.current_frame_index += 1;
        } else if self.playback_state == PlaybackState::Playing {
            self.playback_state = PlaybackState::Paused;
        }

        self.current_frame(recorder)
    }
}
