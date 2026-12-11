#ifndef COMMAND_DEF_H_INCLUDED
#define COMMAND_DEF_H_INCLUDED

extern int next_batch_id;

typedef struct Promo{
    char Aid[16];
    int n;
    char Bid[16];
    int p;
}Promo;

typedef struct Batch{
    int id;
    int qty;
    int unit_cost;
    struct Batch *next;
}Batch;

typedef struct Product{
    char id[16];
    char name[32];
    int total_qty;
    int price;
   struct Product *next;
   struct Batch *batch_head;
   struct Batch *batch_tail;
}Product;

typedef struct Store{
   struct Product *prod_head;
   struct Cart* cart_head;
   int product_count;
   struct Promo promotion;
   int is_have_promo;
   int total_batch;
}Store;


typedef struct Product_list{
    int qty;
    char pid[16];
    int subtotal;
}Product_list;


typedef struct Cart{
    struct Cart* next;
    char id[16];
    Product_list prod_list[105];
    int product_qty;
    int total_price;
}Cart;




Store* init();
int import(char filename[] , int *batch_num , Store *store);
int price(char pid[] , int pri , Store* store);
void set_promo(char a[] , int n , char b[] , int p , Store* store );
int cart_create(char cid[] , Store* store);
int cart_add(char cid[] , char pid[] , int *qty , Store* store);
int cart_checkout(char cid[] , char pid[] , Store* store);
int product_query(char pid[] , Store* store);
void report(Store* store);
int save(char filename[] , Store* store );
int load(char filename[] , Store* store );
void quit(Store* store);



#endif // COMMAND_DEF_H_INCLUDED
