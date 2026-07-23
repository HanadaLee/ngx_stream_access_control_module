# ngx_stream_access_control_module

# Name

A custom nginx stream module for advanced access control based on variables.

# Table of Content

- [ngx\_stream\_access\_control\_module](#ngx_stream_access_control_module)
- [Name](#name)
- [Table of Content](#table-of-content)
- [Status](#status)
- [Synopsis](#synopsis)
- [Installation](#installation)
- [Directives](#directives)
  - [access](#access)
  - [access\_inherit](#access_inherit)
- [Author](#author)
- [License](#license)

# Status

This Nginx module is currently considered experimental. Issues and PRs are welcome if you encounter any problems.

# Synopsis

```nginx
stream {
    server {
        listen 1080;

        # Allow access if $var1 is non-empty and not zero. The allowed session will no longer match the remaining access control rules.
        access allow $var1;

        # Deny access if $var2 is non-empty and not zero
        access deny $var2;

        # Unconditional deny
        access deny;

        # Deny access conditionally with a when block
        when ($remote_addr ~ "192\.168\.") {
            access deny;
        }
    }
}
```

# Installation

To use theses modules, configure your nginx branch with `--add-module=/path/to/ngx_stream_access_control_module`.

if [ngx_condition_module](https://git.hanada.info/hanada/ngx_condition_module) is used, the module will use the `ngx_condition_module`'s condition evaluation logic.

# Directives

## access

**Syntax:** *access allow | deny [variable];*

**Default:** *-*

**Context:** *stream, server, stream when, server when*

The access directive defines an access control rule. When a variable is specified, it is evaluated at runtime, and if it is non-empty and not zero, the rule is considered matched. When no variable is specified, the rule always matches unconditionally.

The `allow` parameter allows access if the condition is met. The allowed session will no longer match the remaining access control rules.
The `deny`  parameter denies access if the condition is met.

if variable is not defined, the rule is considered matched.
```nginx
access deny;
```

## access_inherit

**Syntax:** *access_inherit on | off | before | after;*

**Default:** *access_inherit on;*

**Context:** *stream, server*

Allows altering inheritance rules for the values specified in the `access` directive. By default, the standard inheritance model is used.

The `before` parameter specifies that the rules inherited from the previous configuration level will be applied before the rules specified in the current block.

the `after` parameter specifies that the rules inherited from the previous configuration level will be applied after the rules specified in the current block.

The `off` parameter cancels inheritance of the values from the previous configuration level.

# Author

Hanada im@hanada.info

# License

This Nginx module is licensed under [BSD 2-Clause License](LICENSE).
