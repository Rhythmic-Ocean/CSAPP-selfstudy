void transpose(int *dst, int *src, int dim) {
  int i, j, ii, jj, kk;
  int en = 8 * (dim / 8);
  int v1, v2, v3, v4, v5, v6, v7, v8;

  for (ii = 0; ii < en; ii += 8) {
    for (jj = 0; jj < en; jj += 8) {
      for (i = ii; i < ii + 8; i++) {
        // This one's to prevent conflict miss and also to acheice ILP. Here
        // consecutive loads and stores make it clear to the CPU that the
        // consecutive load and store are not dependent on each other and cpu
        // can just fire the consecutive loads and store orders to the L1 cache
        // without worry
        v1 = src[i * dim + jj];
        v2 = src[i * dim + jj + 1];
        v3 = src[i * dim + jj + 2];
        v4 = src[i * dim + jj + 3];
        v5 = src[i * dim + jj + 4];
        v6 = src[i * dim + jj + 5];
        v7 = src[i * dim + jj + 6];
        v8 = src[i * dim + jj + 7];

        // this also helps with cache hits, as when i runs for the first time we
        // get all cold miss, but hwe have successfully loaded all the rows in
        // the cache. Now next time around it's more likely that the element are
        // already in the cache and the cpu can just grab it
        dst[(jj)*dim + i] = v1;
        dst[(jj + 1) * dim + i] = v2;
        dst[(jj + 2) * dim + i] = v3;
        dst[(jj + 3) * dim + i] = v4;
        dst[(jj + 4) * dim + i] = v5;
        dst[(jj + 5) * dim + i] = v6;
        dst[(jj + 6) * dim + i] = v7;
        dst[(jj + 7) * dim + i] = v8;
      }
    }
  }
  if (en < dim) {
    for (i = 0; i < dim; i++) {
      for (j = 0; j < dim; j++) {
        if (i >= en || j >= en)
          dst[j * dim + i] = src[i * dim + j];
      }
    }
  }
}
