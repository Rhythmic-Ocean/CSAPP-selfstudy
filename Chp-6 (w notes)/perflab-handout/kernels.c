/********************************************************
 * Kernels to be optimized for the CS:APP Performance Lab
 ********************************************************/

#include "defs.h"
#include <stdio.h>
#include <stdlib.h>

/*
 * Please fill in the following team struct
 */
team_t team = {
    "damn", /* Team name */

    "okokok",           /* First member full name */
    "kkkk@nowhere.edu", /* First member email address */

    "sdfdsfs", /* Second member full name (leave blank if none) */
    "sfsdf"    /* Second member email addr (leave blank if none) */
};

/***************
 * ROTATE KERNEL
 ***************/

/******************************************************
 * Your different versions of the rotate kernel go here
 ******************************************************/

/*
 * naive_rotate - The naive baseline version of rotate
 */
char naive_rotate_descr[] = "naive_rotate: Naive baseline implementation";
void naive_rotate(int dim, pixel *src, pixel *dst) {
  int i, j;

  for (i = 0; i < dim; i++)
    for (j = 0; j < dim; j++)
      dst[RIDX(dim - 1 - j, i, dim)] = src[RIDX(i, j, dim)];
}

/*
 * rotate - Your current working version of rotate
 * IMPORTANT: This is the version you will be graded on
 */
char rotate_descr[] = "rotate: Current working version";
char rot2_dis[] = "rot2: fuckkkk";
char rot3_dis[] = "rot3: fuckkkk meeee";
void rotate(int dim, pixel *src, pixel *dst) { naive_rotate(dim, src, dst); }

void rotate1(int dim, pixel *src, pixel *dst) {

  int b_size = 8;
  int i, j, ii, jj;
  int en = b_size * (dim / b_size);
  pixel temp;
  // #define RIDX(i,j,n) ((i)*(n)+(j))
  for (ii = 0; ii < en; ii += b_size) {
    for (jj = 0; jj < en; jj += b_size) {
      for (i = ii; i < ii + b_size; i++) {
        for (j = jj; j < jj + b_size - 1; j += 2) {

          temp = src[RIDX(i, j, dim)];
          dst[RIDX(dim - j - 1, i, dim)] = temp;
          temp = src[RIDX(i, j + 1, dim)];
          dst[RIDX(dim - j - 2, i, dim)] = temp;
        }
      }
    }
  }
}

void rotate2(int dim, pixel *src, pixel *dst) {

  int b_size = 16;
  int i, j, ii, jj;
  pixel temp;

  for (ii = 0; ii < dim; ii += b_size) {
    for (jj = 0; jj < dim; jj += b_size) {
      for (i = ii; i < ii + b_size; i++) {
        int row = i * dim;
        for (j = jj; j < jj + b_size - 1; j += 2) {
          int base_j = dim - j;
          int base_row = row + j;
          temp = src[base_row];
          dst[RIDX((base_j - 1), i, dim)] = temp;

          temp = src[base_row + 1];
          dst[RIDX((base_j - 2), i, dim)] = temp;
        }
      }
    }
  }
}
/*********************************************************************
 * register_rotate_functions - Register all of your different versions
 *     of the rotate kernel with the driver by calling the
 *     add_rotate_function() for each test function. When you run the
 *     driver program, it will test and report the performance of each
 *     registered test function.
 *********************************************************************/

void rotate3(int dim, pixel *src, pixel *dst) {

  int b_size = 16;
  int ob_size = 32;
  int i, j, ii, jj, iii, jjj;
  pixel *dst_ptr;
  pixel *src_ptr;

  for (iii = 0; iii < dim; iii += ob_size) {
    for (jjj = 0; jjj < dim; jjj += ob_size) {
      for (ii = iii; ii < iii + ob_size; ii += b_size) {
        for (jj = jjj; jj < jjj + ob_size; jj += b_size) {
          for (i = ii; i < ii + b_size; i++) {
            int row = i * dim;
            src_ptr = &src[row + jj];
            dst_ptr = &dst[RIDX(dim - jj - 1, i, dim)];
            for (j = jj; j < jj + b_size - 1; j += 2) {
              *dst_ptr = *src_ptr;
              dst_ptr -= dim;
              src_ptr++;
              *dst_ptr = *src_ptr;
              dst_ptr -= dim;
              src_ptr++;
            }
          }
        }
      }
    }
  }
}

void register_rotate_functions() {}

/***************
 * SMOOTH KERNEL
 **************/

/***************************************************************
 * Various typedefs and helper functions for the smooth function
 * You may modify these any way you like.
 **************************************************************/

/* A struct used to compute averaged pixel value */
typedef struct {
  int red;
  int green;
  int blue;
  int num;
} pixel_sum;

/* Compute min and max of two integers, respectively */
static int min(int a, int b) { return (a < b ? a : b); }
static int max(int a, int b) { return (a > b ? a : b); }

/*
 * initialize_pixel_sum - Initializes all fields of sum to 0
 */
static void initialize_pixel_sum(pixel_sum *sum) {
  sum->red = sum->green = sum->blue = 0;
  sum->num = 0;
  return;
}

/*
 * accumulate_sum - Accumulates field values of p in corresponding
 * fields of sum
 */
static void accumulate_sum(pixel_sum *sum, pixel p) {
  sum->red += (int)p.red;
  sum->green += (int)p.green;
  sum->blue += (int)p.blue;
  sum->num++;
  return;
}

/*
 * assign_sum_to_pixel - Computes averaged pixel value in current_pixel
 */
static void assign_sum_to_pixel(pixel *current_pixel, pixel_sum sum) {
  current_pixel->red = (unsigned short)(sum.red / sum.num);
  current_pixel->green = (unsigned short)(sum.green / sum.num);
  current_pixel->blue = (unsigned short)(sum.blue / sum.num);
  return;
}

/*
 * avg - Returns averaged pixel value at (i,j)
 */
static pixel avg(int dim, int i, int j, pixel *src) {
  int ii, jj;
  pixel_sum sum;
  pixel current_pixel;

  initialize_pixel_sum(&sum);
  for (ii = max(i - 1, 0); ii <= min(i + 1, dim - 1); ii++)
    for (jj = max(j - 1, 0); jj <= min(j + 1, dim - 1); jj++)
      accumulate_sum(&sum, src[RIDX(ii, jj, dim)]);

  assign_sum_to_pixel(&current_pixel, sum);
  return current_pixel;
}

static void avg1(int dim, int i, int j, pixel *src, pixel *dst) {
  int ii, jj, num = 0;

  int start_ii = max(i - 1, 0);
  int start_jj = max(j - 1, 0);

  int end_ii = min(i + 1, dim - 1);
  int end_jj = min(j + 1, dim - 1);

  int r = 0;
  int g = 0;
  int b = 0;

  pixel *src_ptr;
  for (ii = start_ii; ii <= end_ii; ii++) {
    src_ptr = &src[RIDX(ii, start_jj, dim)];
    if (start_jj == 0 || end_jj == dim - 1) { // that means we are at the edges
      for (jj = start_jj; jj <= end_jj; jj++) {
        r += (*src_ptr).red;
        g += (*src_ptr).green;
        b += (*src_ptr).blue;
        num++;
        src_ptr++;
      }
    } else {
      r += (*(src_ptr + 2)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
      g += (*(src_ptr + 2)).green + ((*(src_ptr + 1)).green + (*src_ptr).green);
      b += (*(src_ptr + 2)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
      num += 3;
    }
  }
  dst->red = r / num;
  dst->green = g / num;
  dst->blue = b / num;
}

/******************************************************
 * Your different versions of the smooth kernel go here
 ******************************************************/

/*
 * naive_smooth - The naive baseline version of smooth
 */
char naive_smooth_descr[] = "naive_smooth: Naive baseline implementation";
void naive_smooth(int dim, pixel *src, pixel *dst) {
  int i, j;

  for (i = 0; i < dim; i++)
    for (j = 0; j < dim; j++)
      dst[RIDX(i, j, dim)] = avg(dim, i, j, src);
}

/*
 * smooth - Your current working version of smooth.
 * IMPORTANT: This is the version you will be graded on
 */
char smooth_descr[] = "smooth: Current working version";

void smooth(int dim, pixel *src, pixel *dst) {
  int i, j;
  pixel *dst_ptr;
  for (i = 0; i < dim; i++) {
    dst_ptr = dst + i * dim;
    for (j = 0; j < dim; j++) {
      avg1(dim, i, j, src, dst_ptr++);
    }
  }
}

void smooth1(int dim, pixel *src, pixel *dst) {
  int i, j, ii, jj, num = 0;

  int r, g, b;

  int start_ii, start_jj, end_ii, end_jj;

  pixel *dst_ptr;

  pixel *src_ptr;

  for (i = 0; i < dim; i++) {
    dst_ptr = &dst[RIDX(i, 0, dim)];
    for (j = 0; j < dim; j++) {
      start_ii = max(i - 1, 0);
      start_jj = max(j - 1, 0);

      end_ii = min(i + 1, dim - 1);
      end_jj = min(j + 1, dim - 1);

      r = g = b = num = 0;

      if (start_jj == 0 || end_jj == dim - 1) {
        for (ii = start_ii; ii <= end_ii; ii++) {
          src_ptr = &src[RIDX(ii, start_jj, dim)];
          for (jj = start_jj; jj <= end_jj; jj++) {
            r += (*src_ptr).red;
            g += (*src_ptr).green;
            b += (*src_ptr).blue;
            num++;
            src_ptr++;
          }
        }
      } else {
        for (ii = start_ii; ii <= end_ii; ii++) {

          src_ptr = &src[RIDX(ii, start_jj, dim)];

          r += (*(src_ptr + 2)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
          g += (*(src_ptr + 2)).green +
               ((*(src_ptr + 1)).green + (*src_ptr).green);
          b +=
              (*(src_ptr + 2)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
          num += 3;
        }
      }
      dst_ptr->red = r / num;
      dst_ptr->green = g / num;
      dst_ptr->blue = b / num;
      dst_ptr++;
    }
  }
}

void smooth2(int dim, pixel *src, pixel *dst) {
  int i, j, ii, jj, num = 0;

  int r, g, b;

  int start_ii, start_jj, end_ii, end_jj;

  pixel *dst_ptr;

  pixel *src_ptr;

  int outer_i, outer_j;

  int b_size = 1;
  for (outer_i = 0; outer_i < dim; outer_i += b_size) {
    for (outer_j = 0; outer_j < dim; outer_j += b_size) {
      for (i = outer_i; i < outer_i + b_size; i++) {
        dst_ptr = &dst[RIDX(i, outer_j, dim)];
        for (j = outer_j; j < outer_j + b_size; j++) {
          start_ii = max(i - 1, 0);
          start_jj = max(j - 1, 0);

          end_ii = min(i + 1, dim - 1);
          end_jj = min(j + 1, dim - 1);

          r = g = b = num = 0;

          if (start_jj == 0 || end_jj == dim - 1) {
            for (ii = start_ii; ii <= end_ii; ii++) {
              src_ptr = &src[RIDX(ii, start_jj, dim)];
              for (jj = start_jj; jj <= end_jj; jj++) {
                r += (*src_ptr).red;
                g += (*src_ptr).green;
                b += (*src_ptr).blue;
                num++;
                src_ptr++;
              }
            }
          } else {
            for (ii = start_ii; ii <= end_ii; ii++) {

              src_ptr = &src[RIDX(ii, start_jj, dim)];

              r += (*(src_ptr + 2)).red +
                   ((*(src_ptr + 1)).red + (*src_ptr).red);
              g += (*(src_ptr + 2)).green +
                   ((*(src_ptr + 1)).green + (*src_ptr).green);
              b += (*(src_ptr + 2)).blue +
                   ((*(src_ptr + 1)).blue + (*src_ptr).blue);
              num += 3;
            }
          }
          dst_ptr->red = r / num;
          dst_ptr->green = g / num;
          dst_ptr->blue = b / num;
          dst_ptr++;
        }
      }
    }
  }
}

void smooth3(int dim, pixel *src, pixel *dst) {

  int i, j, ii, num = 0;

  int r, g, b;

  int start_ii, end_ii;

  pixel *dst_ptr;

  pixel *src_ptr;

  for (i = 0; i < dim; i++) {
    dst_ptr = dst + i * dim;
    // loop peeling i.e manually taking care of the cases when j = 0 and j =
    // dim-1 for each row
    // when j = 0 at the beginning. This block is just to calcuate for the FIRST
    // COLUMN of the given ith row:
    r = g = b = num = 0;
    start_ii = max(i - 1, 0);
    end_ii = min(i + 1, dim - 1);
    src_ptr = &src[RIDX(start_ii, 0, dim)];
    for (ii = start_ii; ii <= end_ii; ii++) {
      r += ((*(src_ptr + 1)).red + (*src_ptr).red);
      g += ((*(src_ptr + 1)).green + (*src_ptr).green);
      b += ((*(src_ptr + 1)).blue + (*src_ptr).blue);
      num += 2;
      src_ptr += dim;
    }
    dst_ptr->red = r / num;
    dst_ptr->green = g / num;
    dst_ptr->blue = b / num;
    dst_ptr++;
    // after going thru that first one, we now calcuate for the rest of the
    // elements of the row until second to last
    for (j = 1; j < dim - 1; j++) {
      r = g = b = num = 0;
      src_ptr = &src[RIDX(start_ii, j, dim)];
      for (ii = start_ii; ii <= end_ii; ii++) {
        r += (*(src_ptr - 1)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
        g += (*(src_ptr - 1)).green +
             ((*(src_ptr + 1)).green + (*src_ptr).green);
        b += (*(src_ptr - 1)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
        src_ptr += dim;
        num += 3;
      }
      dst_ptr->red = r / num;
      dst_ptr->green = g / num;
      dst_ptr->blue = b / num;
      dst_ptr++;
    }

    r = g = b = num = 0;

    src_ptr = &src[RIDX(start_ii, dim - 1, dim)];
    for (ii = start_ii; ii <= end_ii; ii++) {
      r += ((*(src_ptr - 1)).red + (*src_ptr).red);
      g += ((*(src_ptr - 1)).green + (*src_ptr).green);
      b += ((*(src_ptr - 1)).blue + (*src_ptr).blue);
      num += 2;
      src_ptr += dim;
    }
    dst_ptr->red = r / num;
    dst_ptr->green = g / num;
    dst_ptr->blue = b / num;
  }
}

void smooth4(int dim, pixel *src, pixel *dst) {

  int i, j, ii, num = 0;

  int r, g, b;

  pixel *dst_ptr = dst;

  pixel *src_ptr = src;

  // just calcuating for the first pixel
  r = b = g = 0;
  for (ii = 0; ii <= 1; ii++) {
    r += ((*(src_ptr + 1)).red + (*src_ptr).red);
    g += ((*(src_ptr + 1)).green + (*src_ptr).green);
    b += ((*(src_ptr + 1)).blue + (*src_ptr).blue);
    src_ptr += dim;
  }
  dst_ptr->red = r / 4;
  dst_ptr->green = g / 4;
  dst_ptr->blue = b / 4;
  dst_ptr++;
  // from 1 to dim - 2 pixels in 0th row
  for (j = 1; j < dim - 1; j++) {
    r = g = b = num = 0;
    src_ptr -= (2 * dim - 1);
    for (ii = 0; ii <= 1; ii++) {
      r += (*(src_ptr - 1)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
      g += (*(src_ptr - 1)).green + ((*(src_ptr + 1)).green + (*src_ptr).green);
      b += (*(src_ptr - 1)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
      src_ptr += dim;
    }
    dst_ptr->red = r / 6;
    dst_ptr->green = g / 6;
    dst_ptr->blue = b / 6;
    dst_ptr++;
  }
  // for dim - 1 pixel in 0th row

  r = g = b = 0;

  src_ptr -= (2 * dim - 1);
  for (ii = 0; ii <= 1; ii++) {
    r += ((*(src_ptr - 1)).red + (*src_ptr).red);
    g += ((*(src_ptr - 1)).green + (*src_ptr).green);
    b += ((*(src_ptr - 1)).blue + (*src_ptr).blue);
    src_ptr += dim;
  }
  dst_ptr->red = r / 4;
  dst_ptr->green = g / 4;
  dst_ptr->blue = b / 4;
  dst_ptr++;

  // for 1 to dim -2th row pixels
  for (i = 1; i < dim - 1; i++) {

    r = g = b = 0;
    src_ptr -= (dim + dim + dim - 1);

    for (ii = i - 1; ii <= i + 1; ii++) {
      r += ((*(src_ptr + 1)).red + (*src_ptr).red);
      g += ((*(src_ptr + 1)).green + (*src_ptr).green);
      b += ((*(src_ptr + 1)).blue + (*src_ptr).blue);
      src_ptr += dim;
    }
    dst_ptr->red = r / 6;
    dst_ptr->green = g / 6;
    dst_ptr->blue = b / 6;
    dst_ptr++;

    for (j = 1; j < dim - 1; j++) {
      r = g = b = 0;
      src_ptr -= (dim + dim + dim - 1);
      for (ii = i - 1; ii <= i + 1; ii++) {
        r += (*(src_ptr - 1)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
        g += (*(src_ptr - 1)).green +
             ((*(src_ptr + 1)).green + (*src_ptr).green);
        b += (*(src_ptr - 1)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
        src_ptr += dim;
      }
      dst_ptr->red = r / 9;
      dst_ptr->green = g / 9;
      dst_ptr->blue = b / 9;
      dst_ptr++;
    }

    r = g = b = 0;

    src_ptr -= (dim + dim + dim - 1);
    for (ii = i - 1; ii <= i + 1; ii++) {
      r += ((*(src_ptr - 1)).red + (*src_ptr).red);
      g += ((*(src_ptr - 1)).green + (*src_ptr).green);
      b += ((*(src_ptr - 1)).blue + (*src_ptr).blue);
      src_ptr += dim;
    }
    dst_ptr->red = r / 6;
    dst_ptr->green = g / 6;
    dst_ptr->blue = b / 6;
    dst_ptr++;
  }

  // for dim - 1 th row
  r = b = g = 0;
  src_ptr -= (dim + dim + dim - 1);
  for (ii = dim - 2; ii <= dim - 1; ii++) {
    r += ((*(src_ptr + 1)).red + (*src_ptr).red);
    g += ((*(src_ptr + 1)).green + (*src_ptr).green);
    b += ((*(src_ptr + 1)).blue + (*src_ptr).blue);
    src_ptr += dim;
  }
  dst_ptr->red = r / 4;
  dst_ptr->green = g / 4;
  dst_ptr->blue = b / 4;
  dst_ptr++;
  // from 1 to dim - 2 pixels in dim - 1th row
  for (j = 1; j < dim - 1; j++) {
    r = g = b = 0;
    src_ptr -= (dim + dim - 1);
    for (ii = dim - 2; ii <= dim - 1; ii++) {
      r += (*(src_ptr - 1)).red + ((*(src_ptr + 1)).red + (*src_ptr).red);
      g += (*(src_ptr - 1)).green + ((*(src_ptr + 1)).green + (*src_ptr).green);
      b += (*(src_ptr - 1)).blue + ((*(src_ptr + 1)).blue + (*src_ptr).blue);
      src_ptr += dim;
    }
    dst_ptr->red = r / 6;
    dst_ptr->green = g / 6;
    dst_ptr->blue = b / 6;
    dst_ptr++;
  }
  // for dim - 1 pixel in dim - 1th row

  r = g = b = 0;

  src_ptr -= (dim + dim - 1);
  for (ii = dim - 2; ii <= dim - 1; ii++) {
    r += ((*(src_ptr - 1)).red + (*src_ptr).red);
    g += ((*(src_ptr - 1)).green + (*src_ptr).green);
    b += ((*(src_ptr - 1)).blue + (*src_ptr).blue);
    num += 2;
    src_ptr += dim;
  }
  dst_ptr->red = r / 4;
  dst_ptr->green = g / 4;
  dst_ptr->blue = b / 4;
}

/*********************************************************************
 * register_smooth_functions - Register all of your different versions
 *     of the smooth kernel with the driver by calling the
 *     add_smooth_function() for each test function.  When you run the
 *     driver program, it will test and report the performance of each
 *     registered test function.
 *********************************************************************/

void register_smooth_functions() {
  add_smooth_function(&naive_smooth, naive_smooth_descr);
  add_smooth_function(&smooth, smooth_descr);
  add_smooth_function(&smooth1, "shit");
  add_smooth_function(&smooth2, "shit shit");
  add_smooth_function(&smooth3, "shit shit shit");
  add_smooth_function(&smooth4, "shit shit shit eat shit!!");
  /* ... Register additional test functions here */
}
