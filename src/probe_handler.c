# include "traceroute.h"

static void set_ttl(t_data *data, int ttl)
{
	if (data->method == METHOD_UDP)
	{
		if (setsockopt(data->udp_fd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0)
			error_exit(data, "setsockopt TTL", true);
	}
	else
	{
		if (setsockopt(data->icmp_fd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0)
			error_exit(data, "setsockopt TTL", true);
	}
}

static void send_probe(t_data *data)
{
	gettimeofday(&data->packet.sent_time, NULL);
	if (data->method == METHOD_UDP)
	{
		if (sendto(data->udp_fd, NULL, 0, 0, (struct sockaddr *)&data->target_addr, sizeof(data->target_addr)) < 0)
			error_exit(data, "sendto", true);
	}
	else
	{
		prep_icmp_packet(data->packet.buf);
		if (sendto(data->icmp_fd, data->packet.buf, DEFAULT_ICMP_SIZE, 0, (struct sockaddr *)&data->target_addr, sizeof(data->target_addr)) < 0)
			error_exit(data, "sendto", true);
	}
}

static int parse_read(t_data *data, char *buf, ssize_t bytes, struct sockaddr_in src_addr)
{
	int ret;
	if (data->method == METHOD_UDP)
		ret = handle_embedded_udp(data, buf, bytes, src_addr);
	else
		ret = handle_embedded_icmp(data, buf, bytes, src_addr);
	if (ret <= 0)
		return (ret);
	else
		print_ip(data, src_addr);
	
	int len = snprintf(data->tmp_write_buf, sizeof(data->tmp_write_buf), "%.3fms  ", calc_elapsed(data->packet.sent_time));
	write(1, data->tmp_write_buf, len);
	return ret;
}

static t_read_status read_probe(t_data *data, uint8_t tries)
{
	char res_buf[IP_MAXPACKET];
	struct sockaddr_in src_addr;
	socklen_t addr_len = sizeof(src_addr);

	ssize_t bytes = recvfrom(data->icmp_fd, res_buf, sizeof(res_buf), 0,
								(struct sockaddr *)&src_addr, &addr_len);
	if (bytes < 0)
	{
		if (errno == EINTR)
			return READ_STATUS_SIGNAL;
		else
			error_exit(data, "recvfrom", true);
	}
	int ret = parse_read(data, res_buf, bytes, src_addr);
	if (ret < 0)
		return READ_STATUS_ERROR;
	if (tries == data->tries - 1 && ret == 2)
		return READ_STATUS_FINISHED;
	if (ret == 0)
		return READ_STATUS_IGNORE;
	return READ_STATUS_SUCCESS;
}


void	probe_handler(t_data *data)
{
	fd_set	master, rfds;
	struct timeval timeout;

	FD_ZERO(&master);
	FD_SET(data->icmp_fd, &master);
	printf("traceroute to %s (%s), %d hops max\n", data->target_host, data->target_ip, data->maxhop);
	for (int ttl = data->first_hop; ttl <= data->maxhop; ttl++)
	{
		data->should_print_ip = true;
		int len = snprintf(data->tmp_write_buf, sizeof(data->tmp_write_buf), "%2d   ", ttl);
		write(1, data->tmp_write_buf, len);
		set_ttl(data, ttl);
		if (data->method == METHOD_UDP)
		{
			data->target_addr.sin_port = htons(data->port);
			data->packet.port = data->port;
			data->port++;
		}
		for (uint8_t tries = 0; tries < data->tries; tries++)
		{
			send_probe(data);
			rfds = master;
			int done = 0;
			while (!done)
			{
				// Set timeout for this probe
				timeout.tv_sec = data->wait_time;
				timeout.tv_usec = 0;

				int ret = select(data->icmp_fd + 1, &rfds, NULL, NULL, &timeout);
				if (ret < 0)
				{
					if (errno == EINTR)
						return;
					else
						error_exit(data, "select", true);
				}
				else if (ret > 0 && FD_ISSET(data->icmp_fd, &rfds))
				{
					t_read_status status = read_probe(data, tries);
					if (status == READ_STATUS_SIGNAL || status == READ_STATUS_FINISHED)
					{
						printf("\n");
						success_exit(data, EXIT_SUCCESS);
					}	
					else if (status == READ_STATUS_ERROR)
						error_exit(data, "invalid header length", false);
					else if (status == READ_STATUS_SUCCESS)
						done = 1;
				}
				else if (ret == 0)
				{
					write(1, "*  ", 3);
					done = 1;
				}
			}
		}
		printf("\n");
	}
	success_exit(data, EXIT_FAILURE);		// when dst is not reached, status code 1 is returned
}