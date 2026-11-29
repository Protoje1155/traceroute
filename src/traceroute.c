# include "traceroute.h"

void	set_all_sockopt(t_data *data, int fd)
{
	// set a receive-timeout on the socket
	struct timeval	tv;
	tv.tv_sec = 0;
	tv.tv_usec = 0;
	if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
		error_exit(data, "setsockopt SO_RCVTIMEO", true);

	// set a tos on the socket (tos: lets routers prioritize packets or treat them differently)
	if (data->flag_tos && data->tos > 0)
	{
		if (setsockopt(fd, IPPROTO_IP, IP_TOS, &data->tos, sizeof(data->tos)) < 0)
			error_exit(data, "setsockopt IP_TOS", true);
	}
}

void	init_socket(t_data *data)
{
	data->icmp_fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (data->icmp_fd < 0)
		error_exit(data, "socket icmp", true);

	if (data->method == METHOD_UDP)
	{
		data->udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (data->udp_fd < 0)
			error_exit(data, "socket udp", true);
		set_all_sockopt(data, data->udp_fd);
	}
	else
		set_all_sockopt(data, data->icmp_fd);
}

void	resolve_host(t_data *data)
{
	struct addrinfo		hints, *res;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	// getaddrinfo() queries DNS and returns all available addresses that match the hints
	// It does not need to perform a DNS lookup if target_url is a numeric IPv4 address
	int err = getaddrinfo(data->target_host, NULL, &hints, &res);
	if (err != 0)
		error_exit(data, "unknown host", false);
	struct sockaddr_in *addr = (struct sockaddr_in *)res->ai_addr;
	data->target_ip = ipv4_to_string(addr->sin_addr);
	if (!data->target_ip)
		error_exit(data, "malloc", true);
	data->target_addr.sin_addr = addr->sin_addr;
	data->target_addr.sin_family = AF_INET;
	freeaddrinfo(res);
}

int	main(int argc, char **argv)
{
	t_data	data;

	parse(&data, argc, argv);
	resolve_host(&data);
	init_socket(&data);
	probe_handler(&data);
}
