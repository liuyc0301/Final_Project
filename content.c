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
static int take_stack(Product* pp , int qty , Store* store);
static int cart_gift (Cart* cp , Store* store);
static void cart_del(char cid[] , Store* store);
static int value(Product* pp);
static int is_promo(Cart* cp , char pid[] ,Store* store);



Store* init(){
    Store *store = calloc( 1 , sizeof(Store));
    store->prod_head = NULL;
    store->cart_head = NULL;
    store->product_count = 0;
    store->is_have_promo = 0;
    store->total_batch = 0;
    return store;
}

int import(char filename[] , int *batch_num , Store *store){
    FILE *fp = fopen(filename , "r");
    if(fp == NULL) return -1;
    *batch_num = store_create(fp,store);
    fclose(fp);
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

void set_promo(char a[] , int n , char b[] , int p , Store* store ){
    store->is_have_promo = 1;
    strcpy(store->promotion.Aid ,a);
    strcpy(store->promotion.Bid ,b);
    store->promotion.n = n;
    store->promotion.p = p;
}

int cart_create(char cid[] , Store* store){
    Cart* new_cart = malloc(sizeof(Cart));

    new_cart->next = store->cart_head;
    store->cart_head = new_cart;

    strcpy ( new_cart->id , cid) ;
    new_cart->product_qty = 0;
    new_cart->total_price = 0;
    return 0;
}

int cart_add(char cid[] , char pid[] , int* qty , Store* store){
    if(store->cart_head == NULL) return -1;
    Cart* cp = find_cart( cid , store->cart_head );
    if(cp == NULL) return -1;

    if(store->prod_head == NULL) return -2;
    Product* pp = find_prod( pid , store->prod_head );
    if(pp == NULL) return -2;

    int product_qty = cp->product_qty;
    for(int j = 0 ; j < product_qty ; j++){
            if(strcmp(cp->prod_list[j].pid , pid ) == 0){
                cp->prod_list[j].qty += *qty;
                *qty = cp->prod_list[j].qty ;
                return 0;
            }
    }
    strcpy(cp->prod_list[product_qty].pid , pid);
    cp->prod_list[product_qty].qty = *qty;
    cp->product_qty++;
    return 0;
}

int cart_checkout(char cid[] , char pid[] , Store* store){
    if(store->cart_head == NULL) return -1;
    Cart* cp = find_cart( cid , store->cart_head );
    if(cp == NULL) return -1;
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
    printf("RECEIPT %s\n", cid);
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

int product_query(char pid[] , Store* store){
    if(store->prod_head == NULL) return -1;
    Product* pp =find_prod( pid , store->prod_head);
    if(pp == NULL) return -1;
    if( pp->price != -1){
        printf("QUERY %s %s price=%d stock=%d\n" , pid , pp->name , pp->price , pp->total_qty);
    }
    else{
        printf("QUERY %s %s price=none stock=%d\n" , pid , pp->name , pp->total_qty);
    }
    Batch* curr = pp->batch_head;
    while( curr != NULL ){
        printf("  #%d qty=%d cost=%d\n" , curr->id , curr->qty , curr->unit_cost );
        curr = curr->next;
    }
    return 0;
}

void report(Store* store){
    printf("REPORT\n");
    Product* curr = store->prod_head;
    while(curr != NULL){
        if(curr->total_qty > 0){
            printf("  %s stock=%d value=%d\n" , curr->id , curr->total_qty , value(curr));
        }
        curr = curr->next;
    }
    printf("REVENUE %d\nCOGS %d\nGIFTCOST %d\nPROFIT %d\n" , revenue , cost_of_goods_sold , total_gift_cost , revenue-cost_of_goods_sold-total_gift_cost );
}

int save(char filename[] , Store* store){
    FILE* fp = fopen(filename , "w");
    if(fp == NULL) return-1;
    fprintf( fp , "NEXT_BATCH %d\n" , next_batch_id);
    fprintf( fp , "PRODUCTS %d\n" , store->product_count);
    Product* curr = store->prod_head;
    for(int i = 0 ; i < store->product_count ; i++){
        fprintf( fp , "%s %d\n%s\n" , curr->id , curr->price , curr->name);
        curr = curr->next;
    }
    fprintf( fp , "PROMO %d\n" , store->is_have_promo );
    if(store->is_have_promo){
        fprintf( fp , "%s %d %s %d\n" , store->promotion.Aid , store->promotion.n , store->promotion.Bid , store->promotion.p);
    }
    fprintf( fp , "TOTALS %d %d %d\n" , revenue , cost_of_goods_sold , total_gift_cost );
    fprintf( fp , "BATCHES %d\n" , store->total_batch );
    if( store->total_batch != 0){

        Product * Pcurr = store->prod_head;
        while(Pcurr != NULL){
            Batch* Bcurr = Pcurr->batch_head;
            while(Bcurr != NULL){
                fprintf( fp , "%s %d %d %d\n" , Pcurr->id , Bcurr->id , Bcurr->qty , Bcurr->unit_cost);
                Bcurr = Bcurr->next;
            }
            Pcurr = Pcurr->next;
        }
    }
    fclose(fp);
    return 0;
}

int load(char filename[], Store *store) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) return -1;

    quit(store);
    next_batch_id = 1;
    revenue = cost_of_goods_sold = total_gift_cost = 0;

    char line[256];

    if (fgets(line, sizeof(line), fp)) {
        sscanf(line, "NEXT_BATCH %d", &next_batch_id);
    }
    if (fgets(line, sizeof(line), fp)) {
        sscanf(line, "PRODUCTS %d", &(store->product_count));
    }

    Product *Pprev = NULL;
    for (int i = 0; i < store->product_count; i++) {
        Product *Pcurr = calloc(1, sizeof(Product));
        if (fgets(line, sizeof(line), fp)) {
            sscanf(line, "%15s %d", Pcurr->id, &Pcurr->price);
        }
        if (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            strncpy(Pcurr->name, line, sizeof(Pcurr->name) - 1);
            Pcurr->name[sizeof(Pcurr->name) - 1] = '\0';
        }
        if (Pprev != NULL) Pprev->next = Pcurr;
        else store->prod_head = Pcurr;
        Pprev = Pcurr;
    }

    if (fgets(line, sizeof(line), fp)) {
        sscanf(line, "PROMO %d", &(store->is_have_promo));
    }
    if (store->is_have_promo && fgets(line, sizeof(line), fp)) {
        sscanf(line, "%15s %d %15s %d",
               store->promotion.Aid, &(store->promotion.n),
               store->promotion.Bid, &(store->promotion.p));
    }

    if (fgets(line, sizeof(line), fp)) {
        sscanf(line, "TOTALS %d %d %d", &revenue, &cost_of_goods_sold, &total_gift_cost);
    }
    if (fgets(line, sizeof(line), fp)) {
        sscanf(line, "BATCHES %d", &(store->total_batch));
    }

    for (int i = 0; i < store->total_batch; i++) {
        if (!fgets(line, sizeof(line), fp)) break;
        Batch *Bcurr = calloc(1, sizeof(Batch));
        char pid[16];
        sscanf(line, "%15s %d %d %d", pid, &Bcurr->id, &Bcurr->qty, &Bcurr->unit_cost);

        Product *pp = find_prod(pid, store->prod_head);
        if (pp != NULL) {
            if (pp->batch_tail != NULL) {
                pp->batch_tail->next = Bcurr;
                pp->batch_tail = Bcurr;
            } else {
                pp->batch_head = Bcurr;
                pp->batch_tail = Bcurr;
            }
            pp->total_qty += Bcurr->qty;
        } else {
            free(Bcurr);
        }
    }

    fclose(fp);
    return 0;
}

void quit(Store* store){
    Cart* Ccurr = store->cart_head;
    Cart* Cprev = NULL;
    while(Ccurr != NULL){
        Cprev = Ccurr;
        Ccurr = Ccurr->next;
        free(Cprev);
    }
    Product* Pcurr = store->prod_head;
    Product* Pprev = NULL;
    while(Pcurr != NULL){
        Batch * curr = Pcurr->batch_head;
        Batch * prev = NULL;
        while(curr != NULL){
            prev = curr;
            curr = curr->next;
            free(prev);
        }
        Pprev = Pcurr;
        Pcurr = Pcurr->next;
        free(Pprev);
    }
    store->cart_head= NULL;
    store->prod_head= NULL;
    store->is_have_promo = 0;
    store->product_count = 0;
    store->total_batch = 0;
    memset( &store->promotion ,  0 , sizeof(store->promotion));
    return;
}

int store_create(FILE *fp, Store *store ){
    char buf[140] , id[16] , name[32];
    int unit_cost, qty;
    int batch_num =0;
    while(fgets( buf , 139 , fp) != NULL){
        batch_num++;
        str_process(buf , id , name , &unit_cost , &qty);
        Batch *new_batch = malloc(sizeof(Batch));
        new_batch->id = next_batch_id;
        next_batch_id++;
        store->total_batch++;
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
                if(pp->batch_head != NULL){
                    pp->total_qty += qty;
                    pp->batch_tail->next = new_batch;
                    pp->batch_tail = new_batch;
                }
                else{
                    pp->total_qty += qty;
                    pp->batch_head= new_batch;
                    pp->batch_tail = new_batch;
                }
            }
        }
    }
    return batch_num;
}

void str_process(char buf[] , char id[] , char name[]  , int *unit_cost , int *qty){
    char *p1 , *p2 , *p3 ;
    char cost_buf[128];
    p1 = strstr(buf,"###");
    strncpy(id , buf , p1-buf);
    id[p1-buf] = '\0';
    p2 = strstr(p1+3,"@@@");
    strncpy(name , p1+3 , p2-p1-3);
    name[p2-p1-3] = '\0';
    p3 = strstr(p2+3,"&&&");
    strncpy(cost_buf , p2+3 , p3-p2-3);
    cost_buf[p3-p2-3] = '\0';
    *unit_cost = atoi(p3+3);
    *qty = atoi(cost_buf);
}

Product* find_prod(char id[] ,Product *head){
    if(head == NULL) return NULL;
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

    new_prod->batch_head = new_batch;
    new_prod->batch_tail = new_batch;
}

Cart* find_cart( char id[] , Cart *head ){
    if(head==NULL) return NULL;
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
        for(int j = 0 ; j < qty ; j++){
            if(strcmp(prod_list[j].pid , prod_head->id ) == 0){
                if(prod_head->price == -1){
                    return -2;
                }
                else if(prod_head->total_qty < prod_list[j].qty){
                    strcpy(output_pid , prod_list[j].pid);
                    return -3;
                }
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
    for(int i = 0 ; i < cp->product_qty ; i++){
        Product* pp = find_prod(cp->prod_list[i].pid , store->prod_head);
        int is_p = is_promo( cp , cp->prod_list[i].pid , store);
        int p;
        int pri = pp->price;
        int qty = cp->prod_list[i].qty;
        if(is_p){
            p = store->promotion.p;
        }
        else{
            p = 100;
        }
        int subtotal = (pri * qty * p + 50) / 100;
        cp->prod_list[i].subtotal =subtotal;
        cp->total_price += subtotal;

        if(p==100){
            printf("  %s x%d @%d = %d\n" , pp->id , qty , pri , subtotal);
        }
        else{
            printf("  %s x%d @%d *%d%% = %d\n" , pp->id , qty , pri , p , subtotal);
        }
        cost += take_stack(pp,qty , store);
    }
    return cost;
}

int take_stack(Product* pp , int qty , Store* store){
    int cost = 0;
    while( qty >= pp->batch_head->qty){
        store->total_batch--;
        cost += pp->batch_head->qty * pp->batch_head->unit_cost;
        pp->total_qty -= pp->batch_head->qty;
        qty -= pp->batch_head->qty;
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


int cart_gift(Cart *cp, Store *store) {
    int earned = cp->total_price / 1000;
    int given = 0;
    int gift_cost = 0;

    while (given < earned) {
        Product *min_pp = NULL;
        int min_diff = 0;
        for (Product *pp = store->prod_head; pp != NULL; pp = pp->next) {
            if (pp->total_qty == 0 || pp->price == -1) continue;
            int diff = pp->price - pp->batch_head->unit_cost;
            if (min_pp == NULL || diff < min_diff) {
                min_diff = diff;
                min_pp = pp;
            }
        }
        if (min_pp == NULL) break;
        printf("GIFT %s @%d\n", min_pp->id, min_pp->batch_head->unit_cost);
        gift_cost += take_stack(min_pp, 1, store);
        given++;
    }

    if (given == 0) {
        printf("GIFT none\n");
    }
    if (given < earned) {
        printf("GIFT_SHORT %d\n", earned - given);
    }
    return gift_cost;
}

void cart_del(char cid[], Store *store) {
    Cart *curr = store->cart_head, *prev = NULL;
    while (curr != NULL && strcmp(cid, curr->id) != 0) {
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) return;
    if (prev == NULL) store->cart_head = curr->next;
    else prev->next = curr->next;
    free(curr);
}

int value(Product* pp){
    int v =0;
    Batch* cp = pp->batch_head;
    while(cp != NULL){
        v+= cp->qty * cp->unit_cost;
        cp = cp->next;
    }
    return v;
}

int is_promo(Cart* cp , char pid[] ,Store* store){
    if(store->is_have_promo == 0) return 0;
    if(strcmp(pid , store->promotion.Bid) != 0) return 0;
    for(int i = 0 ; i < cp->product_qty ; i++){
        if(strcmp(cp->prod_list[i].pid , store->promotion.Aid) == 0 && cp->prod_list[i].qty >= store->promotion.n){
            return 1;
        }
    }
    return 0;
}
