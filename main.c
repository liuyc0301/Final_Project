#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command_def.h"



int main(){
    char buf[150];
    Store *store = init();
    while(1){
        if ( scanf("%149s" , buf ) != 1 ){
            return-1;
        }
        if(strcmp(buf , "IMPORT") == 0){
            scanf("%149s" , buf );
            int batch_num;
            int res = import( buf , &batch_num , store);
            if(res == 0){
                printf("OK IMPORT %d\n" , batch_num);
            }
            else if(res == -1){
                printf("ERR FILE_OPEN\n" );
            }
        }
        else if(strcmp(buf , "PRICE") == 0){
            int pri;
            scanf("%149s %d" , buf , &pri);
            int res = price( buf , pri , store);
            if(res == 0){
                printf("OK PRICE %s %d\n" , buf , pri);
            }
            else if(res == -1){
                printf("ERR NO_PRODUCT\n" );
            }
        }
        else if(strcmp(buf , "PROMO") == 0){
            int n,p;
            char a[16],b[16];
            scanf("%s %d %s %d" , a , &n , b , &p);
            int res = promo( a , n , b , p , store);
            if(res == 0){
                printf("OK PROMO\n");
            }
        }
        /*else if(strcmp(buf , "PROMO") == 0){
            int a,n,b,p;
            scanf("%d %d %d %d" , &a , &n , &b , &p);
            promo();
        }*/
    }
    return 0;
}
