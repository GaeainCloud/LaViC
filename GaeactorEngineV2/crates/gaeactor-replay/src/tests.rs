use gaeactor_transmit::{TransmissionChannel, TransmissionEnvelope};
use serde_json::json;
use tempfile::tempdir;

use crate::{PlaybackState, ReplayRecorder, ReviewSession};

#[test]
fn recorder_builds_delta_frames_from_transmissions() {
    let mut recorder = ReplayRecorder::default();

    let frame_index = recorder.push_envelope(&TransmissionEnvelope::new(
        TransmissionChannel::EventStream,
        Some("sim-1".to_string()),
        json!({"event": "created"}),
    ));

    assert_eq!(frame_index, 0);
    assert_eq!(recorder.frame_count(), 1);
    let frames = recorder.snapshot();
    assert_eq!(frames[0].channel, TransmissionChannel::EventStream);
    assert_eq!(frames[0].payload["event"], "created");
}

#[test]
fn review_session_tracks_load_and_control_state() {
    let mut session = ReviewSession::default();

    session.mark_loaded(Some("sim-1".to_string()), 128);
    session.apply_control(
        Some("sim-1".to_string()),
        Some("record-1".to_string()),
        "review",
        "play",
    );

    assert!(session.loaded);
    assert_eq!(session.loaded_review_bytes, 128);
    assert_eq!(session.control_count, 1);
    assert_eq!(session.record_sig.as_deref(), Some("record-1"));
    assert_eq!(session.last_ctrlparam.as_deref(), Some("play"));
    assert_eq!(session.playback_state, PlaybackState::Stopped);
}

#[test]
fn review_session_supports_playback_seek_and_advance() {
    let mut recorder = ReplayRecorder::default();
    recorder.push_envelope(&TransmissionEnvelope::new(
        TransmissionChannel::RuntimeState,
        Some("sim-1".to_string()),
        json!({"frame": 0}),
    ));
    recorder.push_envelope(&TransmissionEnvelope::new(
        TransmissionChannel::RuntimeState,
        Some("sim-1".to_string()),
        json!({"frame": 1}),
    ));
    recorder.push_envelope(&TransmissionEnvelope::new(
        TransmissionChannel::RuntimeState,
        Some("sim-1".to_string()),
        json!({"frame": 2}),
    ));

    let mut session = ReviewSession::default();
    session.mark_loaded(Some("sim-1".to_string()), 64);
    session.set_total_frames(recorder.frame_count());
    session.apply_control(
        Some("sim-1".to_string()),
        Some("record-1".to_string()),
        "prgctrl",
        "2.5",
    );
    session.play();

    assert_eq!(session.playback_speed, 2.5);
    assert_eq!(session.playback_state, PlaybackState::Playing);
    assert_eq!(
        session
            .current_frame(&recorder)
            .expect("frame zero should exist")
            .frame_index,
        0
    );

    let advanced = session
        .advance(&recorder)
        .expect("advance should return frame");
    assert_eq!(advanced.frame_index, 1);

    session.seek_to_frame(99);
    assert_eq!(session.current_frame_index, 2);
    session.pause();
    assert_eq!(session.playback_state, PlaybackState::Paused);
    assert_eq!(
        session
            .current_frame(&recorder)
            .expect("paused frame should still exist")
            .frame_index,
        2
    );

    session.stop();
    assert_eq!(session.playback_state, PlaybackState::Stopped);
    assert_eq!(session.current_frame_index, 0);
    assert!(session.current_frame(&recorder).is_none());
}

#[test]
fn recorder_file_roundtrip_persists_gzip_ndjson_frames() {
    let dir = tempdir().expect("tempdir should exist");
    let path = dir.path().join("replay.ndjson.gz");
    let mut recorder = ReplayRecorder::with_file_output(&path);

    for frame in 0..100 {
        recorder.push_envelope(&TransmissionEnvelope::new(
            TransmissionChannel::RuntimeState,
            Some("sim-file".to_string()),
            json!({ "frame": frame }),
        ));
    }
    drop(recorder);

    let loaded = ReplayRecorder::load_from_file(&path).expect("replay file should load");
    assert_eq!(loaded.frame_count(), 100);
    assert_eq!(
        loaded.frame(99).expect("frame 99 should exist").payload["frame"],
        99
    );
}
