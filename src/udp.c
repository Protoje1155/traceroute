# include "traceroute.h"

int handle_embedded_udp(t_data *data, char *buf, ssize_t bytes, struct sockaddr_in src_addr)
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

	struct iphdr *orig_ip = (struct iphdr *)(buf + offset);
	if (orig_ip->ihl < 5)
		return -1;
	
	// safety check #2
	if (orig_ip->protocol != IPPROTO_UDP || orig_ip->daddr != data->target_addr.sin_addr.s_addr)
		return 0;

	offset += orig_ip->ihl * 4;

	if (bytes < (ssize_t)(offset + sizeof(struct udphdr)))
		return -1;
	struct udphdr *udp_hdr = (struct udphdr *)(buf + offset);

	// does not belong to us
	if (ntohs(udp_hdr->dest) != data->packet.port)
		return 0;

	// hop
	if (icmp->type == ICMP_TIME_EXCEEDED && icmp->code == ICMP_EXC_TTL)
		return 1;
	// final dest
	else if (icmp->type == ICMP_DEST_UNREACH && icmp->code == ICMP_PORT_UNREACH &&
			src_addr.sin_addr.s_addr == data->target_addr.sin_addr.s_addr)
	{
		return 2;
	}
	return 0;
}