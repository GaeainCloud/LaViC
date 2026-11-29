use std::{
    fmt,
    fs::File,
    io::{self, BufRead, BufReader, BufWriter, Write},
    path::{Path, PathBuf},
};

use flate2::{Compression, read::GzDecoder, write::GzEncoder};
use gaeactor_transmit::TransmissionEnvelope;

use crate::{DeltaFrame, PersistedReplayFrame};

struct ReplayFileOutput {
    path: PathBuf,
    writer: BufWriter<GzEncoder<File>>,
}

impl ReplayFileOutput {
    fn open(path: &Path) -> io::Result<Self> {
        let file = File::create(path)?;
        let encoder = GzEncoder::new(file, Compression::default());
        Ok(Self {
            path: path.to_path_buf(),
            writer: BufWriter::new(encoder),
        })
    }

    fn persist_frame(&mut self, frame: &DeltaFrame) -> io::Result<()> {
        let persisted = PersistedReplayFrame::from_frame(frame.clone());
        serde_json::to_writer(&mut self.writer, &persisted).map_err(io::Error::other)?;
        self.writer.write_all(b"\n")?;
        self.writer.flush()?;
        Ok(())
    }
}

impl fmt::Debug for ReplayFileOutput {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("ReplayFileOutput")
            .field("path", &self.path)
            .finish()
    }
}

#[derive(Default)]
pub struct ReplayRecorder {
    next_frame_index: u64,
    frames: Vec<DeltaFrame>,
    file_output: Option<ReplayFileOutput>,
}

impl fmt::Debug for ReplayRecorder {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("ReplayRecorder")
            .field("next_frame_index", &self.next_frame_index)
            .field("frame_count", &self.frames.len())
            .field("file_output", &self.file_output)
            .finish()
    }
}

impl ReplayRecorder {
    pub fn with_file_output(path: &Path) -> Self {
        Self::try_with_file_output(path).expect("replay file output should open")
    }

    pub fn try_with_file_output(path: &Path) -> io::Result<Self> {
        Ok(Self {
            file_output: Some(ReplayFileOutput::open(path)?),
            ..Self::default()
        })
    }

    pub fn load_from_file(path: &Path) -> io::Result<Self> {
        let file = File::open(path)?;
        let decoder = GzDecoder::new(file);
        let reader = BufReader::new(decoder);
        let mut recorder = Self::default();

        for line in reader.lines() {
            let line = line?;
            if line.trim().is_empty() {
                continue;
            }
            let persisted: PersistedReplayFrame =
                serde_json::from_str(&line).map_err(io::Error::other)?;
            recorder.push_frame(persisted.frame);
        }

        Ok(recorder)
    }

    pub fn push_frame(&mut self, frame: DeltaFrame) {
        self.next_frame_index = self.next_frame_index.max(frame.frame_index + 1);
        if let Some(file_output) = &mut self.file_output {
            file_output
                .persist_frame(&frame)
                .expect("replay frame should persist");
        }
        self.frames.push(frame);
    }

    pub fn push_envelope(&mut self, envelope: &TransmissionEnvelope) -> u64 {
        let frame_index = self.next_frame_index;
        self.push_frame(DeltaFrame::from_envelope(frame_index, envelope));
        frame_index
    }

    pub fn snapshot(&self) -> Vec<DeltaFrame> {
        self.frames.clone()
    }

    pub fn frame(&self, index: usize) -> Option<DeltaFrame> {
        self.frames.get(index).cloned()
    }

    pub fn frame_count(&self) -> usize {
        self.frames.len()
    }
}
