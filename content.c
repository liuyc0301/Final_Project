#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "command_def.h"


int next_batch_id = 1;
int revenue = 0 , cost_of_goods_sold = 0 , total_gift_cost = 0;
static int store_create(FILE *fp, Store *store );
static void str_process(char buf[] , char id[] , char name[]  , int *unit_cost , int *qty);
static void insert_new_product( char id[]  , char name[] , int qty , Product *head , Batch *new_batch , Store* store);
static Product* find_prod(char id[] ,Product *head);
static Cart* find_cart(char id[] ,Cart* head);
static int cart_check( Product_list prod_list[] , int qty , char output_pid[]  ,Product* prod_head, int product_count );
static int cart_price( Cart* cp , Store* store);
static int take_stack(Product* pp , int qty);
static int cart_gift (Cart* cp , Store* store);
static void cart_del(char cid[] , Store* store);



Store* init(){
    Store *store = malloc(sizeof(Store));
    /*store->batch_head = NULL;
    store->batch_tail = NULL;*/
    store->prod_head = NULL;
    store->cart_head = NULL;
    store->product_count = 0;
    return store;
}

int import(char filename[] , int *batch_num , Store *store){
    FILE *fp = fopen(filename , "r");
    if(fp == NULL) return -1;
    *batch_num = store_create(fp,store);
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

int cart_create(char cid[] , Store* store){
    Cart* new_cart = malloc(sizeof(Cart));
    if(store->cart_head == NULL){
        store->cart_head = new_cart;
    }
    else{
        new_cart->next = store->cart_head;
        store->cart_head = new_cart;
    }
    if(strcpy ( new_cart->id , cid) == NULL){
        return-1;
    }
    new_cart->next = NULL;
    new_cart->product_qty = 0;
    new_cart->total_price = 0;
    return 0;
}

int cart_add(char cid[] , char pid[] , int qty , Store* store){
    if(store->cart_head == NULL) return -1;
    Cart* cp = find_cart( cid , store->cart_head );
    if(cp == NULL) return -1;

    if(store->prod_head == NULL) return -2;
    Product* pp = find_prod( pid , store->prod_head );
    if(pp == NULL) return -2;

    int product_qty = cp->product_qty;
    for(int j = 0 ; j < product_qty ; j++){
            if(strcmp(cp->prod_list[j].pid , pid ) == 0){
                cp->prod_list[j].qty += qty;
                return 0;
            }
    }
    strcpy(cp->prod_list[product_qty].pid , pid);
    cp->prod_list[product_qty].qty = qty;
    cp->product_qty++;
    return 0;
}

int cart_checkout(char cid[] , char pid[] , Store* store){
    if(store->cart_head == NULL) return -1;
    Cart* cp = find_cart( cid , store->cart_head );
    if(cp == NULL) return -1;
    //printf("123\n");
    int res = cart_check( cp->prod_list , cp->product_qty , pid , store->prod_head , store->product_count);
    if(res == -2) {
        cart_del( cid , store);
        return -2;
    }
    else if(res == -3) {
        cart_del( cid , store);
        return -3;
    }
    else if(res != 0) {
        return -999;
    }
    printf("RECIPT %s\n", cid);
    int cost = cart_price( cp , store);
    printf("TOTAL %d\n", cp->total_price);
    printf("COST %d\n", cost);
    int gift_cost = cart_gift ( cp , store);
    int profit =    cp->total_price - cost - gift_cost;
    printf("PROFIT %d\n" , profit);
    revenue += cp->total_price;
    cost_of_goods_sold += cost;
    total_gift_cost += gift_cost;
    cart_del( cid  , store);
    return 0;
}

int store_create(FILE *fp, Store *store ){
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
            store->product_count++;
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
                store->product_count++;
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
    int istail=0;
    while(strcmp(id,curr->id) > 0 ){
        if(curr->next == NULL) {
            istail = 1;
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    Product *new_prod = malloc(sizeof(Product));
    if(prev == NULL&& !istail ){
        store->prod_head = new_prod;
        new_prod->next = curr;
    }
    else if(istail){
        curr->next = new_prod;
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

Cart* find_cart( char id[] , Cart *head ){
    while(strcmp(id,head->id) != 0 ){
        if(head->next == NULL) return NULL;
        head = head->next;
    }
    return head;
}


int cart_check( Product_list prod_list[] , int qty , char output_pid[]  ,Product* prod_head, int product_count ){
    Product_list buf[105];
    int k = 0;
    for (int i = 0 ; i < product_count ; i++){
        //printf("%s\n" ,prod_head->id);
        for(int j = 0 ; j < qty ; j++){
            //printf("%s %s\n" , prod_list[j].pid , prod_head->id );
            if(strcmp(prod_list[j].pid , prod_head->id ) == 0){
                if(prod_head->price == -1){
                    //printf("-1\n");
                    return -2;
                }
                else if(prod_head->total_qty < prod_list->qty){
                    strcpy(output_pid , prod_list->pid);
                    return -3;
                }
                //printf("123\n");
                buf[k] = prod_list[j];
                k++;
                break;
            }

        }
        prod_head = prod_head->next;
    }
    memcpy( prod_list , buf , sizeof(Product_list)*qty);
    return 0;
}

int cart_price( Cart* cp , Store* store){
    int cost = 0;
    //printf("%d\n" ,cp->product_qty);
    for(int i = 0 ; i < cp->product_qty ; i++){
        Product* pp = find_prod(cp->prod_list[i].pid , store->prod_head);
        int pri = pp->price;
        int qty = cp->prod_list[i].qty;
        int p = pp->promotion;
        int subtotal = (pri * qty * p + 50) / 100;
        cp->prod_list[i].subtotal =subtotal;
        cp->total_price += subtotal;

        if(p==100){
            printf("    %s x%d @%d = %d\n" , pp->id , qty , pri , subtotal);
        }
        else{
            printf("    %s x%d @%d *%d%% = %d\n" , pp->id , qty , pri , p , subtotal);
        }

        cost += take_stack(pp,qty);
    }
    return cost;
}

int take_stack(Product* pp , int qty){
    int cost = 0;
    //printf("%d %d\n",qty,pp->batch_head->qty);
    while( qty >= pp->batch_head->qty){
        cost += pp->batch_head->qty * pp->batch_head->unit_cost;
        pp->total_qty -= qty;
        qty -= pp->batch_head->qty;
        //printf("%d\n",pp->total_qty);
        Batch *curr = pp->batch_head;
        pp->batch_head = curr->next;
        free(curr);
        if(pp->batch_head == NULL) break;
    }
    if(pp->batch_head == NULL){
        pp->batch_tail = NULL;
        return cost;
    }
    cost += qty * pp->batch_head->unit_cost;
    pp->batch_head->qty -= qty;
    pp->total_qty -= qty;
    return cost;
}


int cart_gift (Cart* cp , Store* store){
    int qty = cp->total_price/1000;
    int gift_cost = 0;
    if(qty == 0){
        printf("GIFT none\n");
        return 0;
    }
    while(qty){
        //Product* pp = find_prod(cp->prod_list[0].pid , store->prod_head);
        Product* min_pp = NULL;
        int min;
        for(int i = 0 ; i < cp->product_qty ; i++){
            Product* pp = find_prod(cp->prod_list[i].pid , store->prod_head);
            if(pp->total_qty == 0){
                continue;
            }
            if(min_pp == NULL){
                min = pp->price - pp->batch_head->unit_cost;
                min_pp = pp ;
            }
            else if(min > pp->price - pp->batch_head->unit_cost ){
                min = pp->price - pp->batch_head->unit_cost;
                min_pp = pp ;
            }
        }
        if(min_pp == NULL){
            printf("GIFT_SHORT %d\n" , qty);
            return gift_cost;
        }
        else{
            printf("GIFT %s @%d\n" , min_pp->id , min_pp->batch_head->unit_cost);
            gift_cost += take_stack( min_pp , 1);
        }
        qty--;
    }
    return gift_cost;
}

void cart_del(char cid[] , Store* store){
    Cart* curr = store->cart_head;
    Cart* prev = NULL;
    int istail = 0;
    //printf("123");
     while(strcmp(cid,curr->id) != 0 ){
        if(curr->next == NULL) {
            istail = 1;
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    if(prev == NULL && !istail){
        store->cart_head = store->cart_head->next;
    }
    else if (prev == NULL && istail){
        store->cart_head = NULL;
    }
    else if (istail){
        prev->next = NULL;
    }
    else{
        prev->next = curr->next;
    }
    free(curr);
}
