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
            else {
                printf("IMPORT wrong" );
            }
        }
        else if(strcmp(buf , "PRICE") == 0){
            int pri;
            scanf("%15s %d" , buf , &pri);
            int res = price( buf , pri , store);
            if(res == 0){
                printf("OK PRICE %s %d\n" , buf , pri);
            }
            else if(res == -1){
                printf("ERR NO_PRODUCT\n" );
            }
            else {
                printf("PRICE wrong" );
            }
        }
        else if(strcmp(buf , "PROMO") == 0){
            int n,p;
            char a[16],b[16];
            scanf("%15s %d %15s %d" , a , &n , b , &p);
            set_promo(a, n, b, p, store);
            printf("OK PROMO\n");
        }
        else if(strcmp(buf , "CART") == 0){
            scanf("%15s" , buf);
            int res = cart_create(buf , store);
            if(res == 0){
                printf("OK CART %s\n" , buf);
            }
            else if(res == -1){
                printf("cid is exist\n" );
            }
            else {
                printf("CART wrong" );
            }
        }
        else if(strcmp(buf , "ADD") == 0){
            int qty;
            char cid[16] , pid[16];
            scanf("%15s %15s %d" , cid , pid , &qty);
            int res = cart_add(cid , pid , &qty , store);
            if(res == 0){
                printf("OK ADD %s %s %d\n" , cid , pid , qty);
            }
            else if(res == -1){
                printf("ERR NO_CART\n" );
            }
            else if(res == -2){
                printf("ERR NO_PRODUCT\n" );
            }
            else {
                printf("ADD wrong" );
            }
        }
        else if(strcmp(buf , "CHECKOUT") == 0){
            char cid[16];
            scanf("%15s" , cid );
            int res = cart_checkout(cid , buf , store);
            if(res == 0){
            }
            else if(res == -1){
                printf("ERR NO_CART\n" );
            }
            else if(res == -2){
                printf("ERR NO_PRICE\n" );
            }
            else if(res == -3){
                printf("ERR INSUFFICIENT %s\n" , buf );
            }
            else {
                printf("CHECKOUT wrong" );
            }
        }
        else if(strcmp(buf , "QUERY") == 0){
            scanf("%15s" , buf);
            int res = product_query(buf , store);
            if(res == -1){
                printf("ERR NO_PRODUCT\n" );
            }
        }
        else if(strcmp(buf , "REPORT") == 0){
            report( store );
        }
        else if(strcmp(buf , "SAVE") == 0){
            scanf("%149s" , buf );
            int res = save(buf , store );
            if(res == -1){
                printf("ERR FILE_OPEN\n");
            }
            else if(res == 0){
                printf("OK SAVE\n");
            }
        }
        else if(strcmp(buf , "LOAD") == 0){
            scanf("%149s" , buf );
            int res = load(buf , store );
            if(res == -1){
                printf("ERR FILE_OPEN\n");
            }
            else if(res == 0){
                printf("OK LOAD\n");
            }
        }
        else if(strcmp(buf , "QUIT") == 0){
            printf("BYE\n");
            quit(store);
            free(store);
            return 0;
        }
        else{
            printf("something wrong\n");
        }
    }
    free(store);
    return 0;
}
