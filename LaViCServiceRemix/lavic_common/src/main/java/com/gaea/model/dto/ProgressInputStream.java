package com.gaea.model.dto;

import java.io.FilterInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.function.Consumer;

/**
 * The type Progress input stream.
 */
public class ProgressInputStream extends FilterInputStream {
    private long numRead = 0;
    private long size;
    private Consumer<Double> listener;

    /**
     * Instantiates a new Progress input stream.
     *
     * @param in       the in
     * @param size     the size
     * @param listener the listener
     */
    public ProgressInputStream(InputStream in, long size, Consumer<Double> listener) {
        super(in);
        this.size = size;
        this.listener = listener;
    }

    @Override
    public int read() throws IOException {
        int b = super.read();
        if (b != -1) {
            updateProgress(1);
        }
        return b;
    }

    @Override
    public int read(byte[] b, int off, int len) throws IOException {
        int num = super.read(b, off, len);
        if (num != -1) {
            updateProgress(num);
        }
        return num;
    }

    private void updateProgress(int num) {
        numRead += num;
        double progress = (double) numRead / size;
        listener.accept(progress);
    }
}