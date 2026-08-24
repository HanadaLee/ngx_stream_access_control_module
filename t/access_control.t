#!/usr/bin/perl

# Tests for ngx_stream_access_control_module.

###############################################################################

use warnings;
use strict;

use Test::More;

BEGIN { use FindBin; chdir($FindBin::Bin); }

use lib 'lib';
use Test::Nginx;
use Test::Nginx::Stream qw/ stream /;

###############################################################################

select STDERR; $| = 1;
select STDOUT; $| = 1;

my $t = Test::Nginx->new()->has(qw/stream stream_return ngx_condition_module
	ngx_stream_access_control_module/)->plan(12);

$t->write_file_expand('nginx.conf', <<'EOF');

%%TEST_GLOBALS%%

daemon off;

events {
}

stream {
    %%TEST_GLOBALS_STREAM%%

    map $server_port $parent_deny {
        default       0;
        %%PORT_8087%% 1;
        %%PORT_8088%% 1;
        %%PORT_8089%% 1;
        %%PORT_8090%% 1;
        %%PORT_8091%% 1;
    }

    map $remote_addr $empty {
        default "";
    }

    access deny $parent_deny;

    server {
        listen  127.0.0.1:8080;
        return  ok;
    }

    server {
        listen  127.0.0.1:8081;
        access deny;
        return  denied;
    }

    server {
        listen  127.0.0.1:8082;
        access allow;
        access deny;
        return  allowed;
    }

    server {
        listen  127.0.0.1:8083;
        access deny $remote_addr;
        return  denied;
    }

    server {
        listen  127.0.0.1:8084;
        access deny $empty;
        return  unmatched;
    }

    server {
        listen  127.0.0.1:8085;

        condition blocked bool true;

        when blocked {
            access deny;
        }

        access allow;
        return allowed;
    }

    server {
        listen  127.0.0.1:8086;

        condition blocked bool false;

        when blocked {
            access deny;
        }

        access allow;
        return allowed;
    }

    server {
        listen  127.0.0.1:8087;
        return  inherited;
    }

    server {
        listen  127.0.0.1:8088;
        access allow;
        return  local;
    }

    server {
        listen  127.0.0.1:8089;
        access_inherit before;
        access allow;
        return  before;
    }

    server {
        listen  127.0.0.1:8090;
        access_inherit after;
        access allow;
        return  after;
    }

    server {
        listen  127.0.0.1:8091;
        access_inherit off;
        access allow;
        return  off;
    }
}

EOF

$t->run();

###############################################################################

is(response(8080), 'ok', 'no matching rule');
is(response(8081), '', 'unconditional deny');
is(response(8082), 'allowed', 'first matching allow wins');
is(response(8083), '', 'deny variable');
is(response(8084), 'unmatched', 'empty variable does not match');
is(response(8085), '', 'when rule hit');
is(response(8086), 'allowed', 'when rule miss');
is(response(8087), '', 'inherit parent rules');
is(response(8088), 'local', 'default inheritance keeps local rules');
is(response(8089), '', 'parent rules before local rules');
is(response(8090), 'after', 'parent rules after local rules');
is(response(8091), 'off', 'disable parent rule inheritance');

###############################################################################

sub response {
	return stream('127.0.0.1:' . port(shift))->read();
}

###############################################################################
