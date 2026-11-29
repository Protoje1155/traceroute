# include "traceroute.h"

static void	free_data(t_data *data)
{
	if (data->icmp_fd > 0)
		close(data->icmp_fd);
	if (data->udp_fd > 0)
		close(data->udp_fd);
	if (data->target_host)
		free(data->target_host);
	if (data->target_ip)
		free(data->target_ip);
}

void	error_exit(t_data *data, char *msg, bool use_strerror)
{
	free_data(data);
	if (use_strerror)
	{
		char buf[256];
		snprintf(buf, sizeof(buf), "traceroute: %s: %s", msg, strerror(errno));
		fprintf(stderr, "%s\n", buf);
	}
	else if (msg != NULL)
		fprintf(stderr, "traceroute: %s\n", msg);
	exit(EXIT_FAILURE);
}

void	success_exit(t_data *data, int code)
{
	free_data(data);
	exit(code);
}

void	error_value(t_data *data, char *msg, char *arg)
{
	char buf[128];
	if (arg != NULL)
		snprintf(buf, sizeof(buf), "%s`%s'", msg, arg);
	else
		snprintf(buf, sizeof(buf), "%s", msg);
	error_exit(data, buf, false);
}

char	*ipv4_to_string(struct in_addr addr)
{
	uint8_t *bytes;
	char *str;

	bytes = (uint8_t *)&addr.s_addr;
	str = (char *)malloc(INET_ADDRSTRLEN);
	if (!str)
		return NULL;
	snprintf(str, 16, "%u.%u.%u.%u", bytes[0], bytes[1], bytes[2], bytes[3]);
	return str;
}

double calc_elapsed(struct timeval start)
{
	struct timeval end;
	gettimeofday(&end, NULL);
	return ((end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_usec - start.tv_usec) / 1000.0);
}

static int reverse_dns(struct sockaddr_in *addr, char *host, size_t hostlen)
{
	int ret = getnameinfo(
		(struct sockaddr *)addr,
		sizeof(*addr),
		host,
		hostlen,
		NULL,
		0,
		0
	);
	return ret;
}

void print_ip(t_data *data, struct sockaddr_in addr)
{
	if (!data->should_print_ip)
		return;

	char *ip_str = ipv4_to_string(addr.sin_addr);
	int len;
	if (data->flag_resolve)
	{
		char host[1025];
		reverse_dns(&addr, host, sizeof(host));
		len = snprintf(data->tmp_write_buf, sizeof(data->tmp_write_buf), "%s (%s)  ", ip_str, host);
	}
	else
		len = snprintf(data->tmp_write_buf, sizeof(data->tmp_write_buf), "%s  ", ip_str);
	write(1, data->tmp_write_buf, len);
	data->should_print_ip = false;
	free(ip_str);
}