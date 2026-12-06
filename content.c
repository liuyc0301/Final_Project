#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "command_def.h"


int next_batch_id = 0;
static int create(FILE *fp, Store *store );
static void str_process(char buf[] , char id[] , char name[]  , int *unit_cost , int *qty);
static void insert_new_product( char id[]  , char name[] , int qty , Product *head , Batch *new_batch , Store* store);
static Product* find_prod(char id[] ,Product *head);

Store* init(){
    Store *store = malloc(sizeof(Store));
    /*store->batch_head = NULL;
    store->batch_tail = NULL;*/
    store->prod_head = NULL;
    return store;
}

int import(char filename[] , int *batch_num , Store *store){
    FILE *fp = fopen(filename , "r");
    if(fp == NULL) return -1;
    *batch_num = create(fp,store);
    return 0;
}

int price(char pid[] , int pri , Store* store){
    Product* head = store->prod_head;
    if(head == NULL) return -1;
    Product* pp = find_prod(pid , head);
    if(pp == NULL) return-1;
    pp->price = pri;
    return 0;
}

int promo(char a[] , int n , char b[] , int p , Store* store){
    Product* pa = find_prod( a , store->prod_head);
    Product* pb = find_prod( b , store->prod_head);
    if(pa->total_qty >= n){
        pb->promotion = p;
        return 0;
    }
    return -1;
}

int create(FILE *fp, Store *store ){
    char buf[140] , id[16] , name[32];
    int unit_cost, qty;
    int batch_num =0;
    while(fgets( buf , 139 , fp) != NULL){
        batch_num++;
        str_process(buf , id , name , &unit_cost , &qty);
        Batch *new_batch = malloc(sizeof(Batch));
        /*if ( store->batch_head ==NULL ){
            store->batch_head = new_batch;
            store->batch_tail = new_batch;
            store->batch_tail->next = NULL;
        }
        else{
            store->batch_tail->next = new_batch;
            store->batch_tail = new_batch;
        }*/
        new_batch->id = next_batch_id;
        next_batch_id++;
        new_batch->next = NULL;
        new_batch->qty = qty;
        new_batch->unit_cost = unit_cost;



        if ( store->prod_head ==NULL ){
            Product *new_prod = malloc(sizeof(Product));
            store->prod_head = new_prod;
            strcpy( new_prod->id , id );
            strcpy( new_prod->name , name );
            new_prod->total_qty = qty;
            new_prod->price = -1;
            new_prod->promotion = 100;
            new_prod->next = NULL;
            new_prod->batch_head = new_batch;
            new_prod->batch_tail = new_batch;
        }
        else {
            Product *pp =  find_prod(id , store->prod_head);
            if(pp == NULL){
                insert_new_product( id , name , qty , store->prod_head , new_batch , store);
            }
            else{
                pp->total_qty += qty;
                pp->batch_tail = new_batch;
            }
        }
    }
    return batch_num;
}

void str_process(char buf[] , char id[] , char name[]  , int *unit_cost , int *qty){
    char *p1 , *p2 , *p3 , *p4;
    char cost_buf[128] , qty_buf[128];
    p1 = strstr(buf,"###");
    strncpy(id , buf , p1-buf);
    id[p1-buf] = '\0';
    p2 = strstr(buf,"@@@");
    strncpy(name , p1+3 , p2-p1-3);
    name[p2-p1-3] = '\0';
    p3 = strstr(buf,"&&&");
    strncpy(cost_buf , p2+3 , p3-p2-3);
    p4 = strstr(buf,"\n");
    strncpy(qty_buf , p3+3 , p4-p3-3);
    *unit_cost = atoi(cost_buf);
    *qty = atoi(qty_buf);
}

Product* find_prod(char id[] ,Product *head){
    while(strcmp(id,head->id) != 0 ){
        if(head->next == NULL) return NULL;
        head = head->next;
    }
    return head;
}

void insert_new_product( char id[]  , char name[] , int qty , Product *head , Batch *new_batch , Store* store){
    Product *curr = head;
    Product *prev = NULL;
    while(strcmp(id,curr->id) > 0 ){
        if(curr->next == NULL) break;
        prev = curr;
        curr = curr->next;
    }
    Product *new_prod = malloc(sizeof(Product));
    if(prev == NULL){
        store->prod_head = new_prod;
        new_prod->next = curr;
    }
    else if(prev->next == NULL){
        prev->next = new_prod;
        new_prod->next = NULL;
    }
    else{
        prev->next = new_prod;
        new_prod->next = curr;
    }
    strcpy( new_prod->id , id );
    strcpy( new_prod->name , name );
    new_prod->total_qty = qty;
    new_prod->price = -1;
    new_prod->promotion = 100;
    if(new_prod->batch_head == NULL){
        new_prod->batch_head = new_batch;
        new_prod->batch_tail = new_batch;
    }
    else{
        new_prod->batch_tail->next = new_batch;
        new_prod->batch_tail = new_batch;
    }
}
