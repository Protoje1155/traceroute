# include "traceroute.h"

static long parse_helper(t_data *data, char **argv, int argc, bool *flag, int *i)
{
	*flag = true;
	if (*i+1 == argc)
	{
		char buf[128];
		snprintf(buf, sizeof(buf), "option requires an argument -- '%s'\n%s", argv[*i], INFO_MSG);
		error_exit(data, buf, false);
	}
	(*i)++;
	char *endptr;
	long val = strtol(argv[*i], &endptr, 10);
	if (*endptr != '\0')
		return -1;
	return val;
}

void	parse(t_data *data, int argc, char **argv)
{
	memset(data, 0, sizeof(t_data));

	data->wait_time = DEFAULT_WAIT_TIMEOUT;
	data->first_hop = DEFAULT_TTL;
	data->method = METHOD_UDP;
	data->port = DEFAULT_PORT;
	data->tries = DEFAULT_TRIES;
	data->maxhop = DEFAULT_MAXHOP;

	bool host_found = false;
	for(int i = 1; i < argc; ++i)
	{
		if (!strcmp(argv[i], "-?") || !strcmp(argv[i], "--help"))
		{
			printf(HELP_MSG);
			exit(EXIT_SUCCESS);
		}
		else if (!strcmp(argv[i], "--usage"))
		{
			printf(USAGE_MSG);
			exit(EXIT_SUCCESS);
		}
		else if (!strcmp(argv[i], "-V") || !strcmp(argv[i], "--version"))
		{
			printf("=== traceroute v1.0 ===\n");
			exit(EXIT_SUCCESS);
		}
		else if (!strcmp(argv[i], "--resolve-hostnames"))
			data->flag_resolve = true;
		else if (!strcmp(argv[i], "-t") || !strcmp(argv[i], "--tos"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_tos, &i);
			if (val < 0 || val > 255)
				error_value(data, "invalid TOS value ", argv[i]);
			data->tos = (u_int8_t)val;
		}
		else if (!strcmp(argv[i], "-w") || !strcmp(argv[i], "--wait"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_wait_time, &i);
			if (val < 0 || val > 60)
				error_value(data, "ridiculous waiting time ", argv[i]);
			data->wait_time = (int)val;
		}
		else if (!strcmp(argv[i], "-f") || !strcmp(argv[i], "--first-hop"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_first_hop, &i);
			if (val < 0 || val > 255)
				error_value(data, "impossible distance ", argv[i]);
			data->first_hop = (uint8_t)val;
		}
		else if (!strcmp(argv[i], "-p") || !strcmp(argv[i], "--port"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_port, &i);
			if (val <= 0 || val > 65535)
				error_value(data, "invalid port number ", argv[i]);
			data->port = (uint16_t)val;
		}
		else if (!strcmp(argv[i], "-m") || !strcmp(argv[i], "--max-hop"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_maxhop, &i);
			if (val <= 0 || val > 255)
				error_value(data, "invalid hops value ", argv[i]);
			data->maxhop = (uint8_t)val;
		}
		else if (!strcmp(argv[i], "-q") || !strcmp(argv[i], "--tries"))
		{
			long val = parse_helper(data, argv, argc, &data->flag_tries, &i);
			if (val < 1 || val > 10)
				error_value(data, "number of tries should be between 1 and 10", NULL);
			data->tries = (uint8_t)val;
		}
		else if (!strcmp(argv[i], "-I") || !strcmp(argv[i], "--icmp"))
			data->method = METHOD_ICMP;
		else if (!strcmp(argv[i], "-M") || !strcmp(argv[i], "--type"))
		{
			if (i+1 == argc)
			{
				char buf[128];
				snprintf(buf, sizeof(buf), "option requires an argument -- '%s'\n%s", argv[i], INFO_MSG);
				error_exit(data, buf, false);
			}
			i++;
			if (!strcmp(argv[i], "udp"))
				data->method = METHOD_UDP;
			else if (!strcmp(argv[i], "icmp"))
				data->method = METHOD_ICMP;
			else
				error_value(data, "invalid method ", NULL);
		}
		else if (!host_found)
		{
			data->target_host = strdup(argv[i]);
			if (!data->target_host)
				error_exit(data, "malloc", true);
			host_found = true;
		}
	}
	if (!host_found)
		error_exit(data, "missing host operand\n" INFO_MSG, false);
}