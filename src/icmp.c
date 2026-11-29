# include "traceroute.h"

static uint16_t checksum(void *buf, int count)
{
	uint16_t *data = buf;
	uint32_t sum = 0;

	while (count > 1)
	{
		sum += *data++;
		count -= 2;
	}
	if (count == 1)
		sum += *(uint8_t *)data;
	sum = (sum >> 16) + (sum & 0xFFFF);
	sum += (sum >> 16);
	return (uint16_t)(~sum);
}

static void fill_payload(uint8_t *p)
{
	uint8_t *off =  p + sizeof(struct icmphdr);
	int payload_size = DEFAULT_ICMP_SIZE - (int)sizeof(struct icmphdr);
	for (int i = 0; i < payload_size; i++)
		*off++ = (uint8_t)i;
}

void prep_icmp_packet(uint8_t *buf)
{
	static int counter = 0;
	memset(buf, 0, DEFAULT_ICMP_SIZE);
	struct icmphdr *icmp = (struct icmphdr *)buf;
	icmp->type = ICMP_ECHO;
	icmp->code = 0;
	icmp->un.echo.id = htons(getpid() & 0xFFFF);
	icmp->un.echo.sequence = htons(counter++);
	fill_payload(buf);
	icmp->checksum = checksum(buf, DEFAULT_ICMP_SIZE);
}

int handle_embedded_icmp(t_data *data, char *buf, ssize_t bytes, struct sockaddr_in src_addr)
{
	if (bytes < (ssize_t)sizeof(struct iphdr))
		return -1;
	
	struct iphdr *ip = (struct iphdr *)buf;
	if (ip->ihl < 5)
		return -1;

	// safety check #1
	if (ip->protocol != IPPROTO_ICMP)
		return 0;

	if (bytes < (ssize_t)(ip->ihl * 4 + sizeof(struct icmphdr)))
		return -1;
	struct icmphdr *icmp = (struct icmphdr *)(buf + ip->ihl * 4);

	size_t offset = ip->ihl * 4 + sizeof(struct icmphdr);
	if (bytes < (ssize_t)(offset + sizeof(struct iphdr)))
		return -1;
	
	struct icmphdr *data_icmp_hdr = (struct icmphdr *)(data->packet.buf);

	// hop
	if (icmp->type == ICMP_TIME_EXCEEDED && icmp->code == ICMP_EXC_TTL)
	{
		struct iphdr *orig_ip = (struct iphdr *)(buf + offset);
		if (orig_ip->ihl < 5)
			return -1;
		
		// safety check #2
		if (orig_ip->protocol != IPPROTO_ICMP || orig_ip->daddr != data->target_addr.sin_addr.s_addr)
			return 0;

		offset += orig_ip->ihl * 4;
		if (bytes < (ssize_t)(offset + sizeof(struct icmphdr)))
			return -1;
		struct icmphdr *orig_icmp = (struct icmphdr *)(buf + offset);

		// does not belong to us
		if (ntohs(orig_icmp->un.echo.id) != (getpid() & 0xFFFF) || ntohs(orig_icmp->un.echo.sequence) != ntohs(data_icmp_hdr->un.echo.sequence))
			return 0;
		return 1;
	}
	// final dest
	else if (icmp->type == ICMP_ECHOREPLY && icmp->code == 0 &&
			src_addr.sin_addr.s_addr == data->target_addr.sin_addr.s_addr)
	{
		if (ntohs(icmp->un.echo.id) != (getpid() & 0xFFFF) || ntohs(icmp->un.echo.sequence) != ntohs(data_icmp_hdr->un.echo.sequence))
			return 0;
		return 2;
	}
	return 0;
}
