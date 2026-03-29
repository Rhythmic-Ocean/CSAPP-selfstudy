void col_convert(int *G, int dim) {
  int i, j, ii, jj;
  int r0, r1, r2, r3, r4, r5, r6, r7, r8;
  int en = 8 * (dim / 8);

  for (ii = 0; ii < en; ii += 8) {
    for (jj = ii; jj < en; jj += 8) {
      // ii ==jj means we are inside a diagonal block or a non diagonal
      // block in lower triangle. If we are in former, we wanna miss the
      // lower triangle blobs inside the block, if we are in latter then we
      // wanna skip the entire block!
      if (ii == jj) {
        for (i = ii; i < ii + 8; i++) {
          for (j = i + 1; j < jj + 8; j++) {
            r0 = G[j * dim + i];
            r1 = G[i * dim + j];
            G[j * dim + i] = G[i * dim + j] = r0 || r1;
          }
        }
      } else {
        for (i = ii; i < ii + 8; i++) {
          for (j = jj; j < jj + 5; j += 4) {

            r0 = G[j * dim + i];
            r2 = G[(j + 1) * dim + i];
            r4 = G[(j + 2) * dim + i];
            r6 = G[(j + 3) * dim + i];

            r1 = G[i * dim + j];
            r3 = G[i * dim + j + 1];
            r5 = G[i * dim + j + 2];
            r7 = G[i * dim + j + 3];

            G[j * dim + i] = G[i * dim + j] = r0 || r1;
            G[(j + 1) * dim + i] = G[i * dim + j + 1] = r2 || r3;
            G[(j + 2) * dim + i] = G[i * dim + j + 2] = r4 || r5;
            G[(j + 3) * dim + i] = G[i * dim + j + 3] = r6 || r7;
          }
        }
      }
    }
  }

  for (i = 0; i < dim; i++) {
    for (j = 0; j < dim; j++) {
      if (i >= en || j >= en) {
        r0 = G[j * dim + i];
        r1 = G[i * dim + j];
        G[j * dim + i] = G[i * dim + j] = r0 || r1;
      }
    }
  }
}
