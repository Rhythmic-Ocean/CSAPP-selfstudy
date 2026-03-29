//Performing 2 operations per iteration PLUS using 2 accumulators, this is 2x2 unrolling:
int unrolling(int a[], int n){
  int acc0 = 0;
  int acc1 = 0;
  int i;
  for(i = 0; i < n-1; i+=2){
    acc0+=a[i];
    acc1+=a[i+1];
  }
  int sum = acc0 + acc1;
  for(; i < n; i++){
    sum+= a[i];
  }
  return sum;
}
