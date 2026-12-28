struct Ticket
{
    int number;
};

struct ServiceRequest
{
    int ticket_number;
};

struct ServiceResponse
{
    int ticket_number;
    char letter;
    hyper timestamp;
};

program BAKERY_PROG
{
    version BAKERY_VER
    {
        Ticket GET_TICKET(void) = 1;
        ServiceResponse GET_SERVICE(ServiceRequest) = 2;
    } = 1;
} = 0x20000002;
