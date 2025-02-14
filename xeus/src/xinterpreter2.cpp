/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <string>
#include <utility>
#include <vector>

#include "nlohmann/json.hpp"

#include "xeus/xinterpreter.hpp"

namespace nl = nlohmann;

namespace xeus
{
    class xinterpreter2 : public xinterpreter
    {
    public:
        xinterpreter2() = default;
        virtual ~xinterpreter2() = default;

        void execute_request2(xrequest_context context,
                              send_reply_callback callback,
                              nl::json content,
                              nl::json metadata,
                              execute_request_config config,
                              nl::json user_expressions);
    };

    void xinterpreter2::execute_request2(xrequest_context context,
                                               send_reply_callback callback,
                                               nl::json content,
                                               nl::json metadata,
                                               execute_request_config config,
                                               nl::json user_expressions)
    {
        // Implementation of execute_request2
        // This method can have custom logic for handling the request
        // For now, it just calls the execute_request_impl method
        execute_request_impl(callback, m_execution_count, content, metadata, config, user_expressions);
    }

}