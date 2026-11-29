# pragma once
# include <stdbool.h>
# include <errno.h>
# include <stdio.h>
# include <string.h>
# include <sys/time.h>
# include <stdlib.h>
# include <unistd.h>

# include <sys/socket.h>
# include <netinet/in.h>
# include <netdb.h>
# include <arpa/inet.h>
#include <netinet/ip_icmp.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

# define HELP_MSG \
"Usage: traceroute [OPTION...] HOST\n" \
"Print the route packets trace to network host.\n\n" \
"  -f, --first-hop=NUM        set initial hop distance, i.e., time-to-live\n" \
"  -I, --icmp                 use ICMP ECHO as probe\n" \
"  -m, --max-hop=NUM          set maximal hop count (default: 64)\n" \
"  -M, --type=METHOD          use METHOD (`icmp' or `udp') for traceroute\n" \
"                             operations, defaulting to `udp'\n" \
"  -p, --port=PORT            use destination PORT port (default: 33434)\n" \
"  -q, --tries=NUM            send NUM probe packets per hop (default: 3)\n" \
"      --resolve-hostnames    resolve hostnames\n" \
"  -t, --tos=NUM              set type of service (TOS) to NUM\n" \
"  -w, --wait=NUM             wait NUM seconds for response (default: 3)\n" \
"  -?, --help                 give this help list\n" \
"      --usage                give a short usage message\n" \
"  -V, --version              print program version\n\n" \
"Report bugs to /dev/null.\n"

# define USAGE_MSG \
"Usage: traceroute [-I?V] [-f NUM] [-m NUM] [-M METHOD] [-p PORT]\n" \
"\t\t\t[-q NUM] [-t NUM] [-w NUM] [--first-hop=NUM]\n" \
"\t\t\t[--icmp] [--max-hop=NUM] [--type=METHOD] [--port=PORT]\n" \
"\t\t\t[--tries=NUM] [--resolve-hostnames] [--tos=NUM] [--wait=NUM]\n" \
"\t\t\t[--help] [--usage] [--version] HOST\n"

# define INFO_MSG \
"Try 'traceroute --help' or 'traceroute --usage' for more information."

# define METHOD_UDP 1
# define METHOD_ICMP 2

# define DEFAULT_WAIT_TIMEOUT 3
# define DEFAULT_TTL 1
# define DEFAULT_PORT 33434
# define DEFAULT_TRIES 3
# define DEFAULT_MAXHOP 64
# define DEFAULT_ICMP_SIZE 64

typedef enum s_read_status
{
	READ_STATUS_SIGNAL,
	READ_STATUS_SUCCESS,
	READ_STATUS_FINISHED,
	READ_STATUS_IGNORE,
	READ_STATUS_ERROR
} t_read_status;

typedef struct s_packet
{
    uint8_t			buf[64];
	int				port;
    struct timeval	sent_time;
} t_packet;

typedef struct	s_data
{
	int		max_fd;
	int		icmp_fd;
	int		udp_fd;
	char	*target_host;
	char	*target_ip;
	t_packet	packet;
	char		tmp_write_buf[65535];
	struct sockaddr_in	target_addr;

	bool	arrived_at_dst;
	bool	should_print_ip;
	

	uint8_t		tos;
	uint8_t		first_hop;
	uint8_t		tries;
	uint8_t		maxhop;
	uint16_t	port;
	int			wait_time;
	int			method;
	
	bool	flag_tos;
	bool	flag_wait_time;
	bool	flag_first_hop;
	bool	flag_port;
	bool	flag_tries;
	bool	flag_maxhop;
	bool	flag_resolve;
} t_data;

// utils.c
void	error_exit(t_data *data, char *msg, bool use_strerror);
void	success_exit(t_data *data, int code);
void	error_value(t_data *data, char *msg, char *arg);
char	*ipv4_to_string(struct in_addr addr);
double	calc_elapsed(struct timeval start);
void	print_ip(t_data *data, struct sockaddr_in addr);

//parse.c
void	parse(t_data *data, int argc, char **argv);

// probe_handler.c
void	probe_handler(t_data *data);

// icmp.c
void	prep_icmp_packet(uint8_t *buf);
int		handle_embedded_icmp(t_data *data, char *buf, ssize_t bytes, struct sockaddr_in src_addr);

//udp.c
int		handle_embedded_udp(t_data *data, char *buf, ssize_t bytes, struct sockaddr_in src_addr);

