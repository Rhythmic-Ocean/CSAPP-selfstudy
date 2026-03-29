typedef double *vec_ptr;
typedef double data_t;

long vec_length(vec_ptr u) { return sizeof(u); }

void inner4(vec_ptr u, vec_ptr v, data_t *dest) {
  long i;
  long length = vec_length(u);
  data_t *udata = get_vec_start(u);
  data_t *vdata = get_vec_start(v);
  data_t sum = (data_t)0;
  data_t sum1 = (data_t)0;
  data_t sum2 = (data_t)0;
  data_t sum3 = (data_t)0;
  data_t sum4 = (data_t)0;
  data_t sum5 = (data_t)0;

  for (i = 0; i < length - 5; i += 6) {
    sum = sum + (udata[i] * vdata[i]) + (udata[i + 1] * vdata[i + 1]) +
          (udata[i + 2] * vdata[i + 2]) + (udata[i + 3] * vdata[i + 3]) +
          (udata[i + 4] * vdata[i + 4]) + (udata[i + 5] * vdata[i + 5]);
  }
  sum = sum + sum1 + sum2 + sum3 + sum4 + sum5;

  for (; i < length; i++) {
    sum = sum + udata[i] * vdata[i];
  }
  *dest = sum;
}
